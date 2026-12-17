/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005-2021 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007, 2008 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (c) 2011, Code Aurora Forum. All rights reserved.
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2012, 2013 Google Inc. All rights reserved.
 * Copyright (C) 2014 Igalia S.L.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilder.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryTactics.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderLonghands.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/MatchResult.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Properties/PropertyParser.hpp"
#include "Krystal.Web/CSS/Properties/PropertyQueries.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyParsing.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/RegisteredCustomProperty.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/StyleScope.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyQueries.hpp"
#include "Krystal.Web/CSS/UI/InternalAutoBase.hpp"
#include "Krystal.Web/CSS/UI/Used/NativeAppearance.hpp"
#include "Krystal.Web/CSS/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/CSS/Values/Traits/ComputedStyleDependencies.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Web/CSS/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/CSS/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/CSS/Variables/VariableReference.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD const StyleProperties *
      PositionTryFallbackProperties(const StyleBuilderContext &context) noexcept
    {
      return context.PositionTryFallback ? context.PositionTryFallback->Properties.get() : nullptr;
    }

    KRYS_NODISCARD const CustomPropertyRegistry &Registry(const StyleBuilderState &state) noexcept
    {
      return state.GetDocument().StyleScope().GetCustomPropertyRegistry();
    }

    /// @brief How `unset` applies: "The unset CSS-wide keyword acts as either inherit or initial, depending
    /// on whether the property is inherited or not."
    /// @see https://drafts.csswg.org/css-cascade-4/#inherit-initial
    KRYS_NODISCARD ApplyValueType UnsetValueType(bool isInherited) noexcept
    {
      return isInherited ? ApplyValueType::Inherit : ApplyValueType::Initial;
    }
  }

  size_t StyleBuilder::RollbackCascadeKeyHash::operator()(const RollbackCascadeKey &key) const noexcept
  {
    return CombineFastHashes(key.Origin, key.ScopeOrdinal, key.CascadeLayerPriority);
  }

  StyleBuilder::StyleBuilder(ComputedStyle &style, StyleBuilderContext &&context,
                             const MatchResult &matchResult,
                             PropertyCascade::IncludedProperties &&includedProperties,
                             const HashSet<AnimatableCSSProperty> *animatedProperties,
                             const HashSet<AnimatableCSSProperty> *transitioningProperties) noexcept
      : _cascade(matchResult, krys::move(includedProperties), animatedProperties,
                 PositionTryFallbackProperties(context), transitioningProperties),
        _state(CreateUnique<StyleBuilderState>(style, krys::move(context)))
  {
  }

  StyleBuilder::~StyleBuilder() noexcept = default;

  void StyleBuilder::ApplyAllProperties() noexcept
  {
    if (_cascade.IsEmpty())
    {
      return;
    }

    ApplyTopPriorityProperties();
    ApplyHighPriorityProperties();
    ApplyNonHighPriorityProperties();

    AdjustAfterApplying();
  }

  // Top priority properties affect resolution of high priority properties.
  void StyleBuilder::ApplyTopPriorityProperties() noexcept
  {
    if (_cascade.ApplyLowPriorityOnly())
    {
      return;
    }

    ApplyProperties(FirstTopPriorityProperty, LastTopPriorityProperty);

    auto &style = _state->Style();
    if (computed::IsInterCharacterRubyText(style, _state->GetElement()))
    {
      style.SetTextAlign(computed::TextAlign::Center);
      if (!style.GetWritingMode().IsVerticalTypographic())
      {
        std::ignore = style.SetWritingMode(StyleWritingMode::VerticalLr);
        _state->Font().Invalidate();
      }
    }
  }

  // High priority properties may affect resolution of other properties (they are mostly font related).
  void StyleBuilder::ApplyHighPriorityProperties() noexcept
  {
    if (_cascade.ApplyLowPriorityOnly())
    {
      return;
    }

    ApplyProperties(FirstHighPriorityProperty, LastHighPriorityProperty);
    _state->Font().Update();
    // This needs to apply before other properties for the `lh` unit, but after updating the font.
    ApplyProperties(PropertyId::LineHeight, PropertyId::LineHeight);
  }

  void StyleBuilder::ApplyNonHighPriorityProperties() noexcept
  {
    krys_debug_assert(!_state->Font().IsOutOfDate());

    // Medium priority properties (the coordinating list base properties) determine the lengths of the
    // coordinated value lists, so they apply before the other properties of those lists.
    ApplyProperties(FirstMediumPriorityProperty, LastMediumPriorityProperty);
    ApplyProperties(FirstLowPriorityProperty, LastLowPriorityProperty);
    ApplyLogicalGroupProperties();
    // Any referenced custom properties are already resolved. This will resolve the remaining ones.
    ApplyCustomProperties();

    krys_debug_assert(!_state->Font().IsOutOfDate());
  }

  void StyleBuilder::AdjustAfterApplying() noexcept
  {
    // These depend on nothing but the declarations, so doing them here lets the styles that share the cached
    // result share them too. `AdjustComputedStyle` does the rest.
    auto &style = _state->Style();
    style.SetUsedZIndex(used::ZIndex(style, false, false));
    style.AdjustAnimations();
    style.AdjustTransitions();
    style.AdjustBackgroundLayers();
    style.AdjustMaskLayers();
    style.AdjustScrollTimelines();
    style.AdjustViewTimelines();
  }

  void StyleBuilder::ApplyLogicalGroupProperties() noexcept
  {
    // Properties in a logical property group are applied in author specified order which is maintained
    // separately for them.
    for (auto id : _cascade.LogicalGroupPropertyIds())
    {
      ApplyCascadeProperty(_cascade.LogicalGroupProperty(id));
    }
  }

  void StyleBuilder::ApplyProperties(PropertyId firstProperty, PropertyId lastProperty) noexcept
  {
    if (_cascade.CustomProperties().empty()) KRYS_LIKELY
    {
      return ApplyPropertiesImpl<CustomPropertyCycleTracking::Disabled>(firstProperty, lastProperty);
    }

    return ApplyPropertiesImpl<CustomPropertyCycleTracking::Enabled>(firstProperty, lastProperty);
  }

  template <StyleBuilder::CustomPropertyCycleTracking trackCycles>
  void StyleBuilder::ApplyPropertiesImpl(PropertyId firstProperty, PropertyId lastProperty) noexcept
  {
    for (auto id = ToUnderlying(firstProperty); id <= ToUnderlying(lastProperty); ++id)
    {
      auto propertyId = static_cast<PropertyId>(id);
      krys_debug_assert(propertyId != PropertyId::Custom);
      if (!_cascade.HasNormalProperty(propertyId))
      {
        continue;
      }

      const auto &property = _cascade.NormalProperty(propertyId);

      if constexpr (trackCycles == CustomPropertyCycleTracking::Enabled)
      {
        _inProgressProperties.set(id);
        ApplyCascadeProperty(property);
        _inProgressProperties.reset(id);
      }
      else
      {
        // If we don't have any custom properties, then there can't be any cycles.
        ApplyCascadeProperty(property);
      }
    }
  }

  void StyleBuilder::ApplyCustomProperties() noexcept
  {
    for (const auto &[name, value] : _cascade.CustomProperties())
    {
      if (_appliedCustomProperties.contains(name))
      {
        continue;
      }
      ApplyCustomPropertyImpl(name, value);
    }
  }

  void StyleBuilder::ApplyCustomProperty(const CSSOMStringAtom &name) noexcept
  {
    if (_appliedCustomProperties.contains(name))
    {
      return;
    }

    auto iterator = _cascade.CustomProperties().find(name);
    if (iterator == _cascade.CustomProperties().end())
    {
      return;
    }

    ApplyCustomPropertyImpl(name, iterator->second);
  }

  void StyleBuilder::ApplyCustomPropertyImpl(const CSSOMStringAtom &name,
                                             const PropertyCascade::Property &property) noexcept
  {
    if (!property.Declaration)
    {
      return;
    }

    const auto &customProperty = property.Declaration->Get<specified::CustomProperty>();

    bool inCycle = !_inProgressCustomProperties.insert(name).second;
    if (inCycle)
    {
      auto isNewCycle = _inCycleCustomProperties.insert(name).second;
      if (isNewCycle)
      {
        // Continue resolving dependencies so we detect cycles for them as well.
        std::ignore = ResolveCustomPropertyValue(customProperty);
      }
      return;
    }

    // There may be multiple cycles through the same property. Avoid interference from any previously detected
    // cycles.
    auto savedInCycleProperties = std::exchange(_inCycleCustomProperties, {});

    auto createInvalidOrUnset = [&]() -> ResolvedCustomProperty
    {
      // @see https://drafts.csswg.org/css-variables-2/#invalid-variables
      const auto *registered = Registry(*_state).Get(name);
      // The property is a non-registered custom property:
      // The property is a registered custom property with universal syntax:
      // The computed value is the guaranteed-invalid value.
      if (!registered || registered->Syntax.IsUniversal())
      {
        return computed::CustomProperty::CreateForGuaranteedInvalid(name);
      }
      // Otherwise:
      // ...as if the property’s value had been specified as the unset keyword.
      return GlobalKeyword::Unset;
    };

    auto resolvedValue = ResolveCustomPropertyValue(customProperty);

    if (!resolvedValue || _inCycleCustomProperties.contains(name))
    {
      resolvedValue = createInvalidOrUnset();
    }

    {
      SetForScope levelScope(_state->_currentProperty, &property);
      ApplyCustomProperty(name, krys::move(*resolvedValue));
    }

    _inProgressCustomProperties.erase(name);
    _appliedCustomProperties.insert(name);
    _inCycleCustomProperties.insert(savedInCycleProperties.begin(), savedInCycleProperties.end());
  }

  void StyleBuilder::ApplyCascadeProperty(const PropertyCascade::Property &property) noexcept
  {
    SetForScope levelScope(_state->_currentProperty, &property);
    if (property.Declaration)
    {
      ApplyProperty(property.Id, *property.Declaration, property.Origin);
    }
  }

  bool StyleBuilder::ApplyRollbackCascadeProperty(const PropertyCascade &rollbackCascade,
                                                  PropertyId propertyId) noexcept
  {
    krys_debug_assert(propertyId != PropertyId::Custom);

    const auto *rollbackProperty = [&]() -> const PropertyCascade::Property *
    {
      if (propertyId < FirstLogicalGroupProperty)
      {
        if (rollbackCascade.HasNormalProperty(propertyId))
        {
          return &rollbackCascade.NormalProperty(propertyId);
        }
        return nullptr;
      }
      return rollbackCascade.LastPropertyResolvingLogicalPropertyPair(propertyId,
                                                                      _state->Style().GetWritingMode());
    }();

    if (!rollbackProperty)
    {
      return false;
    }

    if (const auto *declaration = rollbackProperty->Declaration)
    {
      SetForScope levelScope(_state->_currentProperty, rollbackProperty);
      ApplyProperty(propertyId, *declaration, rollbackProperty->Origin);
    }
    return true;
  }

  bool StyleBuilder::ApplyRollbackCascadeCustomProperty(const PropertyCascade &rollbackCascade,
                                                        const CSSOMStringAtom &name) noexcept
  {
    auto iterator = rollbackCascade.CustomProperties().find(name);
    if (iterator == rollbackCascade.CustomProperties().end())
    {
      return false;
    }

    const auto &rollbackProperty = iterator->second;
    if (const auto *declaration = rollbackProperty.Declaration)
    {
      const auto &customProperty = declaration->Get<specified::CustomProperty>();

      SetForScope levelScope(_state->_currentProperty, &rollbackProperty);
      auto resolvedValue = ResolveCustomPropertyValue(customProperty);
      if (!resolvedValue)
      {
        resolvedValue = computed::CustomProperty::CreateForGuaranteedInvalid(name);
      }

      ApplyCustomProperty(name, krys::move(*resolvedValue));
    }
    return true;
  }

  void StyleBuilder::ApplyProperty(PropertyId id, const Property &declaration,
                                   PropertyCascade::Origin cascadeOrigin) noexcept
  {
    krys_debug_assert_msg(!css::IsShorthand(id), "A shorthand property wasn't expanded at parsing time");
    krys_debug_assert_msg(id != PropertyId::Custom, "Custom properties are applied by ApplyCustomProperty");

    const auto *toApply = &ResolveInternalAutoBase(declaration);
    // Holds what's applied when it isn't what was declared.
    Maybe<Property> resolved;
    if (toApply->HasVariableReferences())
    {
      resolved = ResolveVariableReferences(id, *toApply);
      toApply = &*resolved;
    }
    auto &style = _state->Style();

    if (css::IsLogicalPropertyGroupLogicalProperty(id))
    {
      auto newId = css::ResolveDirectionAwareProperty(id, style.GetWritingMode());
      krys_debug_assert(newId != id);
      return ApplyProperty(newId, *toApply, cascadeOrigin);
    }

    if (_state->GetPositionTryFallback())
    {
      const auto &fallback = *_state->GetPositionTryFallback();
      auto declaredId = id;
      id = css::ResolvePositionTryFallbackProperty(id, style.GetWritingMode(), fallback);
      if ((id == PropertyId::AlignSelf || id == PropertyId::JustifySelf) && toApply->HasSpecified())
      {
        auto flipped = css::ResolvePositionTryFallbackSelfAlignment(declaredId, id, *toApply,
                                                                    style.GetWritingMode(), fallback);
        resolved = flipped ? krys::move(*flipped) : Property(id, GlobalKeyword::Unset);
        toApply = &*resolved;
      }
    }

    auto keyword = toApply->IsGlobalKeyword() ? FromKeywordId<GlobalKeyword>(toApply->KeywordId()) : null;
    bool isInherited = css::IsInheritedProperty(id);
    auto valueType = ValueTypeFor(keyword, isInherited, [&](const PropertyCascade &rollbackCascade)
                                  { return ApplyRollbackCascadeProperty(rollbackCascade, id); });
    if (!valueType)
    {
      return;
    }

    // FIXME: Watch the input properties of a `paint()` image's paint worklet (`addCustomPaintWatchProperty`)
    // once paint worklets are ported.

    ApplyLonghand(id, *_state, *toApply, *valueType);

    bool isRevertOrRevertLayer = keyword == GlobalKeyword::Revert || keyword == GlobalKeyword::RevertLayer;
    if (!isRevertOrRevertLayer && cascadeOrigin == PropertyCascade::Origin::Author && _state->GetElement()
        && used::ReplacesNativeAppearance(id, *_state->GetElement()))
    {
      style.SetNativeAppearanceDisabled(true);
    }

    if (keyword != GlobalKeyword::Unset && !isRevertOrRevertLayer
        && _state->IsCurrentPropertyInvalidAtComputedValueTime())
    {
      // @see https://drafts.csswg.org/css-variables-2/#invalid-variables
      // A declaration can be invalid at computed-value time if...
      // When this happens, the computed value is one of the following...
      // Otherwise: Either the property’s inherited value or its initial value depending on whether the
      // property is inherited or not, respectively, as if the property’s value had been specified as the
      // unset keyword
      ApplyLonghand(id, *_state, *toApply, UnsetValueType(isInherited));
    }
  }

  template <typename TApplyRollback>
  Maybe<ApplyValueType> StyleBuilder::ValueTypeFor(Maybe<GlobalKeyword> keyword, bool isInherited,
                                                   TApplyRollback applyRollback) noexcept
  {
    if (!keyword)
    {
      return ApplyValueType::Value;
    }

    switch (*keyword)
    {
      case GlobalKeyword::Initial: return ApplyValueType::Initial;
      case GlobalKeyword::Inherit:
        if (!isInherited)
        {
          _state->Style().SetHasExplicitlyInheritedProperties();
        }
        return ApplyValueType::Inherit;
      case GlobalKeyword::Unset: return UnsetValueType(isInherited);
      case GlobalKeyword::Revert:
      case GlobalKeyword::RevertLayer:
      {
        bool isRevertLayer = *keyword == GlobalKeyword::RevertLayer;
        // In @keyframes, 'revert-layer' rolls back the cascaded value to the author level.
        // We can just not apply the property in order to keep the value from the base style.
        if (isRevertLayer && _isBuildingKeyframeStyle)
        {
          return null;
        }

        // The property's value in the rollback cascade applies instead of this one. Without one, the keyword
        // acts as `unset`.
        const auto *rollbackCascade =
          isRevertLayer ? EnsureRollbackCascadeForRevertLayer() : EnsureRollbackCascadeForRevert();
        if (rollbackCascade && applyRollback(*rollbackCascade))
        {
          return null;
        }
        return UnsetValueType(isInherited);
      }
    }
    krys_unreachable();
  }

  void StyleBuilder::ApplyCustomProperty(const CSSOMStringAtom &name,
                                         ResolvedCustomProperty &&parsedCustomProperty) noexcept
  {
    const auto *registeredCustomProperty = Registry(*_state).Get(name);
    bool isInherited = !registeredCustomProperty || registeredCustomProperty->Inherits;

    auto applyValue = [&](Ref<const computed::CustomProperty> &&valueToApply)
    {
      _state->Style().SetCustomPropertyValue(krys::move(valueToApply), isInherited);
    };

    auto applyInitial = [&]
    {
      if (registeredCustomProperty && registeredCustomProperty->InitialValue)
      {
        applyValue(registeredCustomProperty->InitialValue);
        return;
      }
      applyValue(computed::CustomProperty::CreateForGuaranteedInvalid(name));
    };

    auto applyInherit = [&]
    {
      const auto *parentValue = _state->ParentStyle().InheritedCustomProperties().Get(name);
      if (parentValue && isInherited)
      {
        applyValue(ShareRef(*parentValue));
        return;
      }
      if (const auto *nonInheritedParentValue =
            _state->ParentStyle().NonInheritedCustomProperties().Get(name))
      {
        applyValue(ShareRef(*nonInheritedParentValue));
        return;
      }
      applyInitial();
    };

    krys::SwitchOn(
      krys::move(parsedCustomProperty),
      [&](GlobalKeyword keyword)
      {
        auto valueType = ValueTypeFor(keyword, isInherited, [&](const PropertyCascade &rollbackCascade)
                                      { return ApplyRollbackCascadeCustomProperty(rollbackCascade, name); });
        if (!valueType)
        {
          return;
        }

        krys_debug_assert(*valueType != ApplyValueType::Value);
        if (*valueType == ApplyValueType::Inherit)
        {
          applyInherit();
        }
        else
        {
          applyInitial();
        }
      },
      [&](Ref<const computed::CustomProperty> &&resolved) { applyValue(krys::move(resolved)); });
  }

  const Property &StyleBuilder::ResolveInternalAutoBase(const Property &declaration) noexcept
  {
    const auto *autoBase = declaration.TryInternalAutoBase();
    if (!autoBase)
    {
      return declaration;
    }

    auto appearance = _state->Style().Appearance();
    return appearance == computed::Appearance::Base || appearance == computed::Appearance::BaseSelect
             ? autoBase->Base()
             : autoBase->Auto();
  }

  Property StyleBuilder::ResolveVariableReferences(PropertyId propertyId,
                                                   const Property &declaration) noexcept
  {
    const auto *substitution = declaration.TryPendingSubstitution();
    const auto *resolved = substitution
                             ? substitution->ResolveProperty(*this, declaration.Id())
                             : declaration.TryVariableReference()->ResolveProperty(*this, declaration.Id());

    // @see https://drafts.csswg.org/css-variables-2/#invalid-variables
    // ...as if the property’s value had been specified as the unset keyword.
    if (!resolved || _state->_invalidAtComputedValueTimeProperties.test(ToUnderlying(propertyId)))
    {
      return Property(propertyId, GlobalKeyword::Unset);
    }

    return *resolved;
  }

  RefPtr<const computed::CustomProperty>
    StyleBuilder::ResolveCustomPropertyForContainerQueries(const specified::CustomProperty &value) noexcept
  {
    auto resolvedValue = ResolveCustomPropertyValue(value);
    if (!resolvedValue)
    {
      return computed::CustomProperty::CreateForGuaranteedInvalid(value.Name);
    }

    return krys::SwitchOn(
      *resolvedValue,
      [&](GlobalKeyword keyword) -> RefPtr<const computed::CustomProperty>
      {
        const auto &name = value.Name;
        const auto *registered = Registry(*_state).Get(name);
        bool isInherited = !registered || registered->Inherits;

        auto initial = [&]() -> RefPtr<const computed::CustomProperty>
        {
          if (registered)
          {
            return registered->InitialValue;
          }
          return computed::CustomProperty::CreateForGuaranteedInvalid(name);
        };

        auto inherit = [&]() -> RefPtr<const computed::CustomProperty>
        {
          const auto *parentValue = isInherited
                                      ? _state->ParentStyle().InheritedCustomProperties().Get(name)
                                      : _state->ParentStyle().NonInheritedCustomProperties().Get(name);
          if (parentValue)
          {
            return ShareRefPtr(parentValue);
          }

          return initial();
        };

        switch (keyword)
        {
          case GlobalKeyword::Initial: return initial();
          case GlobalKeyword::Inherit: return inherit();
          case GlobalKeyword::Unset:   return isInherited ? inherit() : initial();
          case GlobalKeyword::Revert:
          case GlobalKeyword::RevertLayer:
            // @see https://drafts.csswg.org/css-conditional-5/#style-container
            // "Cascade-dependent keywords, such as revert and revert-layer, are invalid as values in a style
            // feature, and cause the container style query to be false."
            return nullptr;
        }
        krys_unreachable();
      },
      [](const Ref<const computed::CustomProperty> &resolvedValue) -> RefPtr<const computed::CustomProperty>
      { return resolvedValue; });
  }

  auto StyleBuilder::ResolveCustomPropertyValue(const specified::CustomProperty &value) noexcept
    -> Maybe<ResolvedCustomProperty>
  {
    const auto &name = value.Name;

    if (auto keyword = value.TryGlobalKeyword())
    {
      return ResolvedCustomProperty {*keyword};
    }

    const auto *registered = Registry(*_state).Get(name);

    auto preResolved = krys::SwitchOn(
      value.Value, [&](const Ref<VariableReference> &) -> Maybe<ResolvedCustomProperty> { return null; },
      [&](const Ref<VariableData> &data) -> Maybe<ResolvedCustomProperty>
      {
        if (!registered)
        {
          return ResolvedCustomProperty {computed::CustomProperty::CreateForVariableData(name, Ref {data})};
        }
        return null;
      },
      [&](GlobalKeyword keyword) -> Maybe<ResolvedCustomProperty>
      {
        if (!registered)
        {
          return ResolvedCustomProperty {keyword};
        }
        return null;
      });
    if (preResolved)
    {
      return preResolved;
    }

    auto resolvedData = krys::SwitchOn(
      value.Value, [&](const Ref<VariableReference> &variableReferenceValue) -> RefPtr<VariableData>
      { return variableReferenceValue->ResolveVariableReferences(*this); },
      [&](const Ref<VariableData> &data) -> RefPtr<VariableData> { return data; },
      [&](GlobalKeyword) -> RefPtr<VariableData> { return nullptr; });

    if (!resolvedData)
    {
      return null;
    }

    if (!registered)
    {
      // CSS-wide keywords are allowed in var() fallbacks of unregistered properties.
      if (auto keyword = PropertyParser::ParseGlobalKeyword(resolvedData->TokenRange()))
      {
        return ResolvedCustomProperty {*keyword};
      }

      Ref<VariableData> data = krys::move(resolvedData);
      return ResolvedCustomProperty {computed::CustomProperty::CreateForVariableData(name, krys::move(data))};
    }

    auto dependencies = css::CollectCustomPropertyValueDependencies(
      registered->Syntax, resolvedData->TokenRange(), resolvedData->Context());

    // @see https://drafts.css-houdini.org/css-properties-values-api/#dependency-cycles
    bool hasCycles = false;
    bool isFontDependent = false;

    auto checkDependencies = [&](const auto &propertyDependencies)
    {
      for (auto property : propertyDependencies)
      {
        if (_inProgressProperties.test(ToUnderlying(property)))
        {
          _state->_invalidAtComputedValueTimeProperties.set(ToUnderlying(property));
          hasCycles = true;
        }
        if (property == PropertyId::FontSize)
        {
          isFontDependent = true;
        }
      }
    };

    checkDependencies(dependencies.Properties);

    if (_state->GetElement() && _state->GetElement() == _state->GetDocument().DocumentElement().get())
    {
      checkDependencies(dependencies.RootProperties);
    }

    if (hasCycles)
    {
      return null;
    }

    if (isFontDependent)
    {
      _state->Font().Update();
    }

    return css::ParseCustomPropertyValue(name, registered->Syntax, resolvedData->TokenRange(), *_state,
                                         resolvedData->Context());
  }

  const PropertyCascade *StyleBuilder::EnsureRollbackCascadeForRevert() noexcept
  {
    auto rollbackOrigin = _state->_currentProperty->Origin;

    switch (rollbackOrigin)
    {
      case PropertyCascade::Origin::PositionFallback:
        // "Similar to the Animation Origin, use of the revert value acts as if the property was part of the
        // Author Origin."
        // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-rule
      case PropertyCascade::Origin::Author:           rollbackOrigin = PropertyCascade::Origin::User; break;
      case PropertyCascade::Origin::User:             rollbackOrigin = PropertyCascade::Origin::UserAgent; break;
      case PropertyCascade::Origin::UserAgent:        return nullptr;
    }

    return EnsureRollbackCascade(rollbackOrigin);
  }

  const PropertyCascade *StyleBuilder::EnsureRollbackCascadeForRevertLayer() noexcept
  {
    const auto &property = *_state->_currentProperty;
    auto rollbackLayerPriority = property.CascadeLayerPriority;
    if (!rollbackLayerPriority)
    {
      return EnsureRollbackCascadeForRevert();
    }

    krys_debug_assert(property.FromStyleAttribute == FromStyleAttribute::No
                      || property.CascadeLayerPriority == RuleSet::CascadeLayerPriorityForUnlayered);

    // Style attribute reverts to the regular author style.
    if (property.FromStyleAttribute == FromStyleAttribute::No)
    {
      --rollbackLayerPriority;
    }

    return EnsureRollbackCascade(property.Origin, property.StyleScopeOrdinal, rollbackLayerPriority);
  }

  const PropertyCascade *
    StyleBuilder::EnsureRollbackCascade(PropertyCascade::Origin maximumOrigin, Maybe<ScopeOrdinal> scope,
                                        Maybe<CascadeLayerPriority> maximumLayerPriority) noexcept
  {
    RollbackCascadeKey key {static_cast<uint32>(maximumOrigin),
                            static_cast<uint32>(static_cast<int32>(scope.value_or(ScopeOrdinal::Element))),
                            static_cast<uint32>(maximumLayerPriority.value_or(0))};
    auto [iterator, isNewEntry] = _rollbackCascades.try_emplace(key);
    if (isNewEntry)
    {
      iterator->second =
        CreateUnique<const PropertyCascade>(_cascade, maximumOrigin, scope, maximumLayerPriority);
    }
    return iterator->second.get();
  }
}
