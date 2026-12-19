#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractor.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Extractor/ComputedStyleExtractorGenerated.hpp"
#include "Krystal.Web/CSS/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/CSSOM/ShorthandSerialiser.hpp"
#include "Krystal.Web/CSS/Properties/PropertyParser.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/Interpolation.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/ComposedTreeAncestorIterator.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    /// @brief @p node, or the element that text and other nodes have the style of.
    KRYS_NODISCARD Element *StyledElementOf(Node *node) noexcept
    {
      if (!node)
      {
        return nullptr;
      }
      auto *element = DynamicDowncast<Element>(*node);
      return element ? element : dom::ComposedTreeAncestors(*node).First();
    }

    /// @brief Whether @p element's style would be the same after a style update.
    KRYS_NODISCARD bool IsStyleUpToDate(Element &element) noexcept
    {
      const auto &document = element.NodeDocument();
      if (element.StyleValidity() != StyleValidity::Valid || document.HasPendingFullStyleRebuild())
      {
        return false;
      }
      if (!document.ChildNeedsStyleRecalc())
      {
        return true;
      }
      // FIXME: Animations. A property with a running keyframe effect doesn't have a valid style.

      // What container queries in it match can change with any layout.
      auto isQueryContainer = [](const Element &candidate)
      {
        const auto *style = candidate.BoxStyle();
        return style && style->ContainerType() != computed::ContainerType::Normal;
      };
      if (isQueryContainer(element))
      {
        return false;
      }

      // Something in the tree is out of date. It matters if this style inherits from it, or if it's a sibling
      // that selectors look at.
      const auto *child = &element;
      for (auto &ancestor : dom::ComposedTreeAncestors(element))
      {
        bool isSiblingOutOfDate =
          ancestor.DirectChildNeedsStyleRecalc() && child->StyleIsAffectedByPreviousSibling();
        if (isSiblingOutOfDate || ancestor.StyleValidity() != StyleValidity::Valid
            || isQueryContainer(ancestor))
        {
          return false;
        }
        child = &ancestor;
      }
      return true;
    }

    /// @brief Whether the resolved value of longhand @p id is a used value, which needs layout.
    /// @see https://drafts.csswg.org/cssom-1/#resolved-values
    KRYS_NODISCARD bool IsLonghandUsedValue(PropertyId id, const ComputedStyle &style,
                                            const RenderElement &renderer) noexcept
    {
      bool isBox = renderer.IsRenderBox();
      switch (ResolveDirectionAwareProperty(id, style.GetWritingMode()))
      {
        case PropertyId::Top:
        case PropertyId::Right:
        case PropertyId::Bottom:
        case PropertyId::Left:
        case PropertyId::MarginTop:
        case PropertyId::MarginRight:
        case PropertyId::MarginBottom:
        case PropertyId::MarginLeft:    return isBox;
        case PropertyId::PaddingTop:    return isBox && !style.PaddingTop().IsFixed();
        case PropertyId::PaddingRight:  return isBox && !style.PaddingRight().IsFixed();
        case PropertyId::PaddingBottom: return isBox && !style.PaddingBottom().IsFixed();
        case PropertyId::PaddingLeft:   return isBox && !style.PaddingLeft().IsFixed();
        case PropertyId::Width:
        case PropertyId::Height:
          // They don't apply to inline boxes, and SVG shapes have none.
          return !renderer.IsRenderOrLegacyRenderSVGModelObject()
                 && (!renderer.IsInline() || renderer.IsBlockLevelReplacedOrAtomicInline());
        case PropertyId::GridTemplateColumns:
        case PropertyId::GridTemplateRows:    return renderer.IsRenderGrid();
        // Lengths in these can be relative to the reference box.
        case PropertyId::PerspectiveOrigin:
        case PropertyId::Transform:
        case PropertyId::TransformOrigin:     return true;
        default:                              return false;
      }
    }

    KRYS_NODISCARD bool IsUsedValue(PropertyId id, const ComputedStyle &style,
                                    const RenderElement &renderer) noexcept
    {
      if (!IsShorthand(id))
      {
        return IsLonghandUsedValue(id, style, renderer);
      }
      auto longhands = ShorthandForProperty(id);
      return std::ranges::any_of(longhands, [&](PropertyId longhand)
                                 { return IsLonghandUsedValue(longhand, style, renderer); });
    }

    template <typename TRange>
    KRYS_NODISCARD Ref<MutableStyleProperties> CopyPropertiesOf(const ComputedStyleExtractor &extractor,
                                                                const TRange &ids) noexcept
    {
      List<Property> properties;
      for (auto id : ids)
      {
        if (auto property = extractor.GetProperty(id))
        {
          properties.push_back(krys::move(*property));
        }
      }
      return MutableStyleProperties::Create(krys::move(properties));
    }
  }

  struct ComputedStyleExtractor::ExtractedStyle
  {
    /// @brief The style made for the value when an accelerated animation of it isn't in the element's.
    UniquePtr<ComputedStyle> Animated {};
    const ComputedStyle *Style {nullptr};
  };

  ComputedStyleExtractor::ComputedStyleExtractor(
    Node *node, const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
      : ComputedStyleExtractor(StyledElementOf(node), pseudoElementIdentifier)
  {
  }

  ComputedStyleExtractor::ComputedStyleExtractor(
    Element *element, const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
      : _element(ShareRefPtr(element)), _pseudoElementIdentifier(pseudoElementIdentifier)
  {
  }

#pragma region Style

  void ComputedStyleExtractor::UpdateStyleIfNeeded(Element &element) noexcept
  {
    Ref document = ShareRef(element.NodeDocument());
    document->TreeScopeStyle().FlushPendingUpdate();
    if (!IsStyleUpToDate(element))
    {
      document->UpdateStyleIfNeeded();
    }
  }

  const ComputedStyle *ComputedStyleExtractor::ElementStyle() const noexcept
  {
    return _element ? _element->ComputedStyle(_pseudoElementIdentifier) : nullptr;
  }

  const RenderElement *ComputedStyleExtractor::Renderer() const noexcept
  {
    if (_pseudoElementIdentifier)
    {
      return Styleable(*_element, _pseudoElementIdentifier).Renderer();
    }
    return _element->HasDisplayContents() ? nullptr : _element->Renderer();
  }

  auto ComputedStyleExtractor::StyleWith(PropertyId id, UpdateLayout updateLayout) const noexcept
    -> ExtractedStyle
  {
    if (!_element || !IsExposed(id))
    {
      return {};
    }

    if (updateLayout == UpdateLayout::Yes)
    {
      UpdateStyleIfNeeded(*_element);

      const auto *renderer = Renderer();
      if (id == PropertyId::Display && !renderer)
      {
        // An SVG element whose conditions, such as `systemLanguage`, aren't met has no display.
        auto *svgElement = DynamicDowncast<SVGElement>(*_element);
        if (svgElement && !svgElement->IsValid())
        {
          return {};
        }
      }

      const auto *style = ElementStyle();
      // FIXME: Find out what in a shadow tree needs layout, rather than laying out for every property.
      // FIXME: Frames. A document in a frame has to lay out its parent document when its style depends on the
      // frame's size.
      if (_element->IsInShadowTree() || (style && renderer && IsUsedValue(id, *style, *renderer)))
      {
        Ref document = ShareRef(_element->NodeDocument());
        document->UpdateLayoutIgnorePendingStylesheets(
          {layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
           layout::LayoutOptions::TreatContentVisibilityAutoAsVisible},
          _element.get());
      }
    }

    if (lerp::IsAccelerated(id))
    {
      Styleable styleable(*_element, _pseudoElementIdentifier);
      if (styleable.Renderer() && styleable.IsRunningAcceleratedAnimationOfProperty(id))
      {
        auto animated = styleable.Renderer()->AnimatedStyle();
        const auto *style = animated.get();
        return {.Animated = krys::move(animated), .Style = style};
      }
    }
    return {.Style = ElementStyle()};
  }

#pragma endregion

#pragma region Values

  Maybe<Property> ComputedStyleExtractor::GetProperty(
    PropertyId id, UpdateLayout updateLayout,
    ComputedStyleExtractorState::PropertyValueType valueType) const noexcept
  {
    krys_debug_assert(!IsShorthand(id));
    auto text = PropertyValueSerialisation(id, updateLayout, valueType);
    if (text.empty())
    {
      return null;
    }
    return PropertyParser::ParseStylePropertyLonghand(id, text, UASheetParserContext());
  }

  CSSOMString ComputedStyleExtractor::PropertyValueSerialisation(
    PropertyId id, UpdateLayout updateLayout,
    ComputedStyleExtractorState::PropertyValueType valueType) const noexcept
  {
    auto extracted = StyleWith(id, updateLayout);
    if (!extracted.Style)
    {
      return {};
    }

    switch (id)
    {
      // These serialise from their longhands' values, as they do in a declaration block.
      case PropertyId::Gap:
      case PropertyId::GridArea:
      case PropertyId::GridColumn:
      case PropertyId::GridRow:
      case PropertyId::GridTemplate: return SerialiseShorthandValue(*this, id);
      default:                       break;
    }

    bool isResolved = valueType == ComputedStyleExtractorState::PropertyValueType::Resolved;
    return PropertyValueSerialisationInStyle(*extracted.Style, id, isResolved ? Renderer() : nullptr,
                                             valueType);
  }

  CSSOMString ComputedStyleExtractor::PropertyValueSerialisationInStyle(
    const ComputedStyle &style, PropertyId id, const RenderElement *renderer,
    ComputedStyleExtractorState::PropertyValueType valueType) const noexcept
  {
    krys_debug_assert(IsExposed(id));
    ComputedStyleExtractorState state {
      .ValueType = valueType,
      .Style = style,
      .Element = _element,
      .PseudoElementIdentifier = _pseudoElementIdentifier,
      .Renderer = renderer,
    };
    StringBuilder builder;
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, id);
    return krys::move(builder).ToString();
  }

  const ComputedStyle *ComputedStyleExtractor::StyleWithCustomProperties() const noexcept
  {
    if (_element)
    {
      UpdateStyleIfNeeded(*_element);
    }
    return ElementStyle();
  }

  CSSOMString ComputedStyleExtractor::CustomPropertyValueSerialisation(
    const CSSOMStringAtom &propertyName) const noexcept
  {
    const auto *style = StyleWithCustomProperties();
    return style ? CustomPropertyValueSerialisationInStyle(*style, propertyName) : CSSOMString {};
  }

  CSSOMString ComputedStyleExtractor::CustomPropertyValueSerialisationInStyle(
    const ComputedStyle &style, const CSSOMStringAtom &propertyName) noexcept
  {
    const auto *value = style.CustomPropertyValue(propertyName);
    return value ? value->PropertyValueSerialisation(style) : CSSOMString {};
  }

#pragma endregion

#pragma region Editing

  Ref<MutableStyleProperties>
    ComputedStyleExtractor::CopyProperties(Span<const PropertyId> ids) const noexcept
  {
    return CopyPropertiesOf(*this, ids);
  }

  Ref<MutableStyleProperties> ComputedStyleExtractor::CopyProperties() const noexcept
  {
    return CopyPropertiesOf(*this, AllLonghandProperties());
  }

  CSSOMString ComputedStyleExtractor::FontSizeTextPreferringKeyword() const noexcept
  {
    if (_element)
    {
      _element->NodeDocument().UpdateLayoutIgnorePendingStylesheets();
    }
    const auto *style = ElementStyle();
    if (!style)
    {
      return {};
    }

    const auto &font = style->GetFontDescription();
    if (auto keyword = font.KeywordSizeAsIdentifier(); keyword != KeywordId::Invalid)
    {
      return CSSOMString(ToString(keyword));
    }
    return FormatCSSNumberValue(SerialisableNumber {.Value = font.UnzoomedComputedSize(), .Suffix = u8"px"});
  }

  bool ComputedStyleExtractor::UseFixedFontDefaultSize() const noexcept
  {
    const auto *style = ElementStyle();
    return style && style->GetFontDescription().UseFixedDefaultSize();
  }

  bool ComputedStyleExtractor::HasSameValue(const Property &property) const noexcept
  {
    if (!_element)
    {
      return false;
    }
    if (property.Id() == PropertyId::FontSize && property.IsKeywordId())
    {
      // The computed value is a length, but the style has the keyword it's from.
      _element->NodeDocument().UpdateLayoutIgnorePendingStylesheets();
      const auto *style = ElementStyle();
      if (style && style->GetFontDescription().KeywordSizeAsIdentifier() == property.KeywordId())
      {
        return true;
      }
    }
    auto computed = GetProperty(property.Id());
    return computed && computed->HasSameValueAs(property);
  }

#pragma endregion
}
