#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilder.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryTactics.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilderLonghands.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/PropertyOrder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Properties/PropertyQueries.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyQueries.hpp"
#include "Krystal.Web/CSS/UI/InternalAutoBase.hpp"
#include "Krystal.Web/CSS/UI/Used/NativeAppearance.hpp"
#include "Krystal.Web/CSS/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD const StyleProperties *FallbackProperties(const ComputationInputs &inputs) noexcept
    {
      const auto &fallback = inputs.PositionTryFallback;
      return fallback ? fallback->Properties.get() : nullptr;
    }

    /// @brief How `initial`, `inherit` or `unset` applies to a property that @p isInherited or not.
    KRYS_NODISCARD ApplyValueType ValueTypeOf(GlobalKeyword keyword, bool isInherited) noexcept
    {
      bool inherits = keyword == GlobalKeyword::Inherit || (keyword == GlobalKeyword::Unset && isInherited);
      return inherits ? ApplyValueType::Inherit : ApplyValueType::Initial;
    }
  }

  ComputedStyleBuilder::ComputedStyleBuilder(
    ComputedStyle &style, ComputationInputs &&inputs, const MatchResult &matchResult,
    PropertyCascade::IncludedProperties &&includedProperties,
    const HashSet<AnimatableCSSProperty> *animatedProperties,
    const HashSet<AnimatableCSSProperty> *transitioningProperties) noexcept
      : _cascade(matchResult, krys::move(includedProperties), animatedProperties, FallbackProperties(inputs),
                 transitioningProperties),
        _context(CreateUnique<ComputationContext>(style, krys::move(inputs))), _values(*_context, _cascade)
  {
  }

  ComputedStyleBuilder::~ComputedStyleBuilder() noexcept = default;

#pragma region Order

  void ComputedStyleBuilder::ApplyAllProperties() noexcept
  {
    if (!_cascade.IsEmpty())
    {
      ApplyFirstProperties();
      ApplyRemainingProperties();
    }
  }

  void ComputedStyleBuilder::ApplyFirstProperties() noexcept
  {
    // What's left out of a partial cascade is in the style already.
    if (_cascade.IsPartial())
    {
      return;
    }

    Apply(property_order::BeforeFont);
    ApplyInterCharacterRuby();
    Apply(property_order::Font);
    _context->Font().Update();
    Apply(property_order::AfterFont);
  }

  void ComputedStyleBuilder::ApplyRemainingProperties() noexcept
  {
    Apply(property_order::ListLengths);
    for (auto i = ToUnderlying(FirstNormalProperty); i <= ToUnderlying(LastNormalProperty); ++i)
    {
      auto id = static_cast<PropertyId>(i);
      if (_cascade.HasNormalProperty(id) && !property_order::IsOrdered(id))
      {
        ApplyProperty(id, _cascade.NormalProperty(id));
      }
    }
    // A logical property and the physical one it stands for are one property, so the last one declared has to
    // be applied last. They also come after `position` and the rest of what `anchor()` depends on.
    for (auto id : _cascade.LogicalGroupPropertyIds())
    {
      ApplyProperty(id, _cascade.LogicalGroupProperty(id));
    }
    _values.ResolveCustomProperties();
    krys_debug_assert_msg(!_context->Font().IsOutOfDate(),
                          "A property that the font depends on isn't ordered");

    CompleteStyle();
  }

  void ComputedStyleBuilder::Apply(Span<const PropertyId> ids) noexcept
  {
    for (auto id : ids)
    {
      if (_cascade.HasNormalProperty(id))
      {
        ApplyProperty(id, _cascade.NormalProperty(id));
      }
    }
  }

  void ComputedStyleBuilder::ApplyInterCharacterRuby() noexcept
  {
    auto &style = _context->Style();
    if (!computed::IsInterCharacterRubyText(style, _context->GetElement()))
    {
      return;
    }
    // The author's `text-align` is applied after this, and replaces it.
    style.SetTextAlign(computed::TextAlign::Center);
    if (!style.GetWritingMode().IsVerticalTypographic())
    {
      std::ignore = style.SetWritingMode(StyleWritingMode::VerticalLr);
      _context->Font().Invalidate();
    }
  }

  void ComputedStyleBuilder::CompleteStyle() noexcept
  {
    // These depend on nothing but the declarations, so doing them here lets the styles that share the cached
    // result share them too. `AdjustComputedStyle` does the rest.
    auto &style = _context->Style();
    style.SetUsedZIndex(used::ZIndex(style, false, false));
    style.AdjustAnimations();
    style.AdjustTransitions();
    style.AdjustBackgroundLayers();
    style.AdjustMaskLayers();
    style.AdjustScrollTimelines();
    style.AdjustViewTimelines();
  }

#pragma endregion

#pragma region Values

  void ComputedStyleBuilder::ApplyProperty(PropertyId declaredId,
                                           const PropertyCascade::Property &property) noexcept
  {
    krys_debug_assert_msg(!css::IsShorthand(declaredId), "Shorthands are expanded when they're parsed");
    krys_debug_assert_msg(declaredId != PropertyId::Custom, "ValueResolver applies custom properties");

    SetForScope current(_context->_currentProperty, &property);
    auto &style = _context->Style();

    const auto *declaration = property.Declaration;
    if (const auto *autoBase = declaration->TryInternalAutoBase())
    {
      declaration = &autoBase->For(style.Appearance());
    }
    // Holds the declaration if it isn't the one that won the cascade.
    Maybe<Property> replaced;
    if (declaration->HasVariableReferences())
    {
      replaced = _values.Substitute(declaredId, *declaration);
      declaration = &*replaced;
    }

    if (css::IsLogicalPropertyGroupLogicalProperty(declaredId))
    {
      declaredId = css::ResolveDirectionAwareProperty(declaredId, style.GetWritingMode());
    }

    auto id = declaredId;
    if (const auto &fallback = _context->GetPositionTryFallback())
    {
      id = css::ResolvePositionTryFallbackProperty(declaredId, style.GetWritingMode(), *fallback);
      if ((id == PropertyId::AlignSelf || id == PropertyId::JustifySelf) && declaration->HasSpecified())
      {
        auto flipped = css::ResolvePositionTryFallbackSelfAlignment(declaredId, id, *declaration,
                                                                    style.GetWritingMode(), *fallback);
        replaced = flipped ? krys::move(*flipped) : Property(id, GlobalKeyword::Unset);
        declaration = &*replaced;
      }
    }

    bool isInherited = css::IsInheritedProperty(id);
    if (!declaration->IsGlobalKeyword())
    {
      ApplyLonghand(id, *_context, *declaration, ApplyValueType::Value);
      if (_context->IsCurrentPropertyInvalidAtComputedValueTime())
      {
        // @see https://drafts.csswg.org/css-variables-2/#invalid-variables
        ApplyLonghand(id, *_context, *declaration, ValueTypeOf(GlobalKeyword::Unset, isInherited));
      }
      DisableNativeAppearanceFor(id, property.Origin);
      return;
    }

    auto keyword = *FromKeywordId<GlobalKeyword>(declaration->KeywordId());
    if (keyword == GlobalKeyword::Revert || keyword == GlobalKeyword::RevertLayer)
    {
      if (_values.KeepsValue(keyword))
      {
        return;
      }
      if (const auto *earlier = _values.RollBack(keyword, declaredId))
      {
        ApplyProperty(declaredId, *earlier);
        return;
      }
      ApplyLonghand(id, *_context, *declaration, ValueTypeOf(GlobalKeyword::Unset, isInherited));
      return;
    }

    if (keyword == GlobalKeyword::Inherit && !isInherited)
    {
      style.SetHasExplicitlyInheritedProperties();
    }
    ApplyLonghand(id, *_context, *declaration, ValueTypeOf(keyword, isInherited));
    DisableNativeAppearanceFor(id, property.Origin);
  }

  void ComputedStyleBuilder::DisableNativeAppearanceFor(PropertyId id,
                                                        PropertyCascade::Origin origin) noexcept
  {
    const auto *element = _context->GetElement();
    if (origin == PropertyCascade::Origin::Author && element && used::ReplacesNativeAppearance(id, *element))
    {
      _context->Style().SetNativeAppearanceDisabled(true);
    }
  }

#pragma endregion
}
