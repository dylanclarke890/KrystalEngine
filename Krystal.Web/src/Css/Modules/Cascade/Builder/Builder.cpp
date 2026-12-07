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

#include "Krystal.Web/Css/Modules/Cascade/Builder/Builder.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/Css/Internals/Rules/RuleSet.hpp"
#include "Krystal.Web/Css/Internals/Scope.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/AnchorPositionEvaluator.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderGenerated.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderStateInlines.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Modules/Cascade/MatchResult.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/Css/Modules/PropertiesValuesApi/RegisteredCustomProperty.hpp"
#include "Krystal.Web/Css/Modules/UI/Specified/InternalAutoBase.hpp"
#include "Krystal.Web/Css/Modules/Values/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Modules/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Values/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/CustomPropertyValue.hpp"
#include "Krystal.Web/Css/Values/KeywordValue.hpp"
#include "Krystal.Web/Css/Values/PendingSubstitutionValue.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/VariableReferenceValue.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/StyleCustomPropertyData.hpp"
#include "Krystal.Web/Style/Adjuster.hpp"

namespace krys::web::style
{
  namespace
  {
    KRYS_NODISCARD const css::StyleProperties *
      PositionTryFallbackProperties(const BuilderContext &context) noexcept
    {
      return context.PositionTryFallback ? context.PositionTryFallback->Properties.get() : nullptr;
    }

    KRYS_NODISCARD const CustomPropertyRegistry &Registry(const BuilderState &state) noexcept
    {
      return state.GetDocument().StyleScope().GetCustomPropertyRegistry();
    }
  }

  size_t Builder::RollbackCascadeKeyHash::operator()(const RollbackCascadeKey &key) const noexcept
  {
    return CombineFastHashes(key.Origin, key.ScopeOrdinal, key.CascadeLayerPriority);
  }

  Builder::Builder(RenderStyle &style, BuilderContext &&context, const MatchResult &matchResult,
                   PropertyCascade::IncludedProperties &&includedProperties,
                   const HashSet<AnimatableCSSProperty> *animatedProperties,
                   const HashSet<AnimatableCSSProperty> *transitioningProperties) noexcept
      : _cascade(matchResult, krys::move(includedProperties), animatedProperties,
                 PositionTryFallbackProperties(context), transitioningProperties),
        _state(CreateUnique<BuilderState>(style, krys::move(context)))
  {
  }

  Builder::~Builder() noexcept = default;

  void Builder::ApplyAllProperties() noexcept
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
  void Builder::ApplyTopPriorityProperties() noexcept
  {
    if (_cascade.ApplyLowPriorityOnly())
    {
      return;
    }

    ApplyProperties(css::FirstTopPriorityProperty, css::LastTopPriorityProperty);
    _state->AdjustStyleForInterCharacterRuby();
  }

  // High priority properties may affect resolution of other properties (they are mostly font related).
  void Builder::ApplyHighPriorityProperties() noexcept
  {
    if (_cascade.ApplyLowPriorityOnly())
    {
      return;
    }

    ApplyProperties(css::FirstHighPriorityProperty, css::LastHighPriorityProperty);
    _state->UpdateFont();
    // This needs to apply before other properties for the `lh` unit, but after updating the font.
    ApplyProperties(css::PropertyId::LineHeight, css::PropertyId::LineHeight);
  }

  void Builder::ApplyNonHighPriorityProperties() noexcept
  {
    krys_debug_assert(!_state->FontDirty());

    // Medium priority properties (the coordinating list base properties) determine the lengths of the
    // coordinated value lists, so they apply before the other properties of those lists.
    ApplyProperties(css::FirstMediumPriorityProperty, css::LastMediumPriorityProperty);
    ApplyProperties(css::FirstLowPriorityProperty, css::LastLowPriorityProperty);
    ApplyLogicalGroupProperties();
    // Any referenced custom properties are already resolved. This will resolve the remaining ones.
    ApplyCustomProperties();

    krys_debug_assert(!_state->FontDirty());
  }

  void Builder::AdjustAfterApplying() noexcept
  {
    Adjuster::AdjustFromBuilder(_state->Style());
  }

  void Builder::ApplyLogicalGroupProperties() noexcept
  {
    // Properties in a logical property group are applied in author specified order which is maintained
    // separately for them.
    for (auto id : _cascade.LogicalGroupPropertyIds())
    {
      ApplyCascadeProperty(_cascade.LogicalGroupProperty(id));
    }
  }

  void Builder::ApplyProperties(css::PropertyId firstProperty, css::PropertyId lastProperty) noexcept
  {
    if (_cascade.CustomProperties().empty()) KRYS_LIKELY
    {
      return ApplyPropertiesImpl<CustomPropertyCycleTracking::Disabled>(firstProperty, lastProperty);
    }

    return ApplyPropertiesImpl<CustomPropertyCycleTracking::Enabled>(firstProperty, lastProperty);
  }

  template <Builder::CustomPropertyCycleTracking trackCycles>
  void Builder::ApplyPropertiesImpl(css::PropertyId firstProperty, css::PropertyId lastProperty) noexcept
  {
    for (auto id = ToUnderlying(firstProperty); id <= ToUnderlying(lastProperty); ++id)
    {
      auto propertyId = static_cast<css::PropertyId>(id);
      krys_debug_assert(propertyId != css::PropertyId::Custom);
      if (!_cascade.HasNormalProperty(propertyId))
      {
        continue;
      }

      const auto &property = _cascade.NormalProperty(propertyId);

      if constexpr (trackCycles == CustomPropertyCycleTracking::Enabled)
      {
        _state->_inProgressProperties.set(id);
        ApplyCascadeProperty(property);
        _state->_inProgressProperties.reset(id);
      }
      else
      {
        // If we don't have any custom properties, then there can't be any cycles.
        ApplyCascadeProperty(property);
      }
    }
  }

  void Builder::ApplyCustomProperties() noexcept
  {
    for (const auto &[name, value] : _cascade.CustomProperties())
    {
      if (_state->_appliedCustomProperties.contains(name))
      {
        continue;
      }
      ApplyCustomPropertyImpl(name, value);
    }
  }

  void Builder::ApplyCustomProperty(const CSSOMStringAtom &name) noexcept
  {
    if (_state->_appliedCustomProperties.contains(name))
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

  void Builder::ApplyCustomPropertyImpl(const CSSOMStringAtom &name,
                                        const PropertyCascade::Property &property) noexcept
  {
    if (!property.CssValue)
    {
      return;
    }

    Ref customPropertyValue = ShareRef(
      const_cast<css::CustomPropertyValue &>(Downcast<css::CustomPropertyValue>(*property.CssValue)));

    bool inCycle = !_state->_inProgressCustomProperties.insert(name).second;
    if (inCycle)
    {
      auto isNewCycle = _state->_inCycleCustomProperties.insert(name).second;
      if (isNewCycle)
      {
        // Continue resolving dependencies so we detect cycles for them as well.
        std::ignore = ResolveCustomPropertyValue(*customPropertyValue);
      }
      return;
    }

    // There may be multiple cycles through the same property. Avoid interference from any previously detected
    // cycles.
    auto savedInCycleProperties = std::exchange(_state->_inCycleCustomProperties, {});

    auto createInvalidOrUnset = [&]() -> ResolvedCustomProperty
    {
      // https://drafts.csswg.org/css-variables-2/#invalid-variables
      const auto *registered = Registry(*_state).Get(name);
      // The property is a non-registered custom property:
      // The property is a registered custom property with universal syntax:
      // The computed value is the guaranteed-invalid value.
      if (!registered || registered->Syntax.IsUniversal())
      {
        return CustomProperty::CreateForGuaranteedInvalid(name);
      }
      // Otherwise:
      // ...as if the property’s value had been specified as the unset keyword.
      return css::GlobalKeyword::Unset;
    };

    auto resolvedValue = ResolveCustomPropertyValue(*customPropertyValue);

    if (!resolvedValue || _state->_inCycleCustomProperties.contains(name))
    {
      resolvedValue = createInvalidOrUnset();
    }

    {
      SetForScope levelScope(_state->_currentProperty, &property);
      ApplyCustomProperty(name, krys::move(*resolvedValue));
    }

    _state->_inProgressCustomProperties.erase(name);
    _state->_appliedCustomProperties.insert(name);
    _state->_inCycleCustomProperties.insert(savedInCycleProperties.begin(), savedInCycleProperties.end());
  }

  void Builder::ApplyCascadeProperty(const PropertyCascade::Property &property) noexcept
  {
    SetForScope levelScope(_state->_currentProperty, &property);
    if (property.CssValue)
    {
      ApplyProperty(property.Id, const_cast<css::Value &>(*property.CssValue), property.Origin);
    }
  }

  bool Builder::ApplyRollbackCascadeProperty(const PropertyCascade &rollbackCascade,
                                             css::PropertyId propertyId) noexcept
  {
    krys_debug_assert(propertyId != css::PropertyId::Custom);

    const auto *rollbackProperty = [&]() -> const PropertyCascade::Property *
    {
      if (propertyId < css::FirstLogicalGroupProperty)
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

    if (const auto *value = rollbackProperty->CssValue)
    {
      SetForScope levelScope(_state->_currentProperty, rollbackProperty);
      ApplyProperty(propertyId, const_cast<css::Value &>(*value), rollbackProperty->Origin);
    }
    return true;
  }

  bool Builder::ApplyRollbackCascadeCustomProperty(const PropertyCascade &rollbackCascade,
                                                   const CSSOMStringAtom &name) noexcept
  {
    auto iterator = rollbackCascade.CustomProperties().find(name);
    if (iterator == rollbackCascade.CustomProperties().end())
    {
      return false;
    }

    const auto &rollbackProperty = iterator->second;
    if (const auto *value = rollbackProperty.CssValue)
    {
      Ref customPropertyValue =
        ShareRef(const_cast<css::CustomPropertyValue &>(Downcast<css::CustomPropertyValue>(*value)));

      SetForScope levelScope(_state->_currentProperty, &rollbackProperty);
      auto resolvedValue = ResolveCustomPropertyValue(*customPropertyValue);
      if (!resolvedValue)
      {
        resolvedValue = CustomProperty::CreateForGuaranteedInvalid(name);
      }

      ApplyCustomProperty(name, krys::move(*resolvedValue));
    }
    return true;
  }

  void Builder::ApplyProperty(css::PropertyId id, css::Value &value,
                              PropertyCascade::Origin cascadeOrigin) noexcept
  {
    krys_debug_assert_msg(!css::IsShorthand(id), "A shorthand property wasn't expanded at parsing time");
    krys_debug_assert_msg(id != css::PropertyId::Custom,
                          "Custom properties are applied by ApplyCustomProperty");

    auto valueToApply = ResolveInternalAutoBaseFunction(value);
    valueToApply = ResolveVariableReferences(id, *valueToApply);
    auto &style = _state->Style();

    if (css::IsLogicalPropertyGroupLogicalProperty(id))
    {
      auto newId = css::ResolveDirectionAwareProperty(id, style.GetWritingMode());
      krys_debug_assert(newId != id);
      return ApplyProperty(newId, *valueToApply, cascadeOrigin);
    }

    if (_state->GetPositionTryFallback())
    {
      const auto &fallback = *_state->GetPositionTryFallback();
      auto declaredId = id;
      id = AnchorPositionEvaluator::ResolvePositionTryFallbackProperty(id, style.GetWritingMode(), fallback);
      if ((id == css::PropertyId::AlignSelf || id == css::PropertyId::JustifySelf)
          && Is<css::TypedValueBase>(*valueToApply))
      {
        auto flipped = AnchorPositionEvaluator::ResolvePositionTryFallbackSelfAlignment(
          declaredId, id, *valueToApply, style.GetWritingMode(), fallback);
        valueToApply = flipped ? Ref<css::Value> {krys::move(flipped)}
                               : Ref<css::Value> {css::KeywordValue::Create(css::ValueId::Unset)};
      }
    }

    auto valueId = valueToApply->ValueId();
    auto valueType = [&]
    {
      if (valueId == css::ValueId::Inherit)
      {
        return ApplyValueType::Inherit;
      }
      if (valueId == css::ValueId::Initial)
      {
        return ApplyValueType::Initial;
      }
      return ApplyValueType::Value;
    }();

    bool isUnset = valueId == css::ValueId::Unset;
    bool isRevert = valueId == css::ValueId::Revert;
    bool isRevertLayer = valueId == css::ValueId::RevertLayer;
    bool isRevertOrRevertLayer = isRevert || isRevertLayer;

    if (isRevertOrRevertLayer)
    {
      // In @keyframes, 'revert-layer' rolls back the cascaded value to the author level.
      // We can just not apply the property in order to keep the value from the base style.
      if (isRevertLayer && _state->_isBuildingKeyframeStyle)
      {
        return;
      }

      const auto *rollbackCascade =
        isRevert ? EnsureRollbackCascadeForRevert() : EnsureRollbackCascadeForRevertLayer();

      if (rollbackCascade)
      {
        // With the rollback cascade built, we need to obtain the property and apply it. If the property is
        // not present, then we behave like "unset." Otherwise we apply the property instead of our own.
        if (ApplyRollbackCascadeProperty(*rollbackCascade, id))
        {
          return;
        }
      }
    }

    auto isInheritedProperty = [&]
    {
      return css::IsInheritedProperty(id);
    };

    auto unsetValueType = [&]
    {
      // https://drafts.csswg.org/css-cascade-4/#inherit-initial
      // The unset CSS-wide keyword acts as either inherit or initial, depending on whether the property is
      // inherited or not.
      return isInheritedProperty() ? ApplyValueType::Inherit : ApplyValueType::Initial;
    };

    if (isUnset || isRevertOrRevertLayer)
    {
      valueType = unsetValueType();
    }

    if (valueType == ApplyValueType::Inherit && !isInheritedProperty())
    {
      style.SetHasExplicitlyInheritedProperties();
    }

    // FIXME: Watch the input properties of a `paint()` image's paint worklet (`addCustomPaintWatchProperty`)
    // once paint worklets are ported.

    BuilderGenerated::ApplyProperty(id, *_state, *valueToApply, valueType);

    if (!isRevertOrRevertLayer)
    {
      _state->DisableNativeAppearanceIfNeeded(id, cascadeOrigin);
    }

    if (!isUnset && !isRevertOrRevertLayer && _state->IsCurrentPropertyInvalidAtComputedValueTime())
    {
      // https://drafts.csswg.org/css-variables-2/#invalid-variables
      // A declaration can be invalid at computed-value time if...
      // When this happens, the computed value is one of the following...
      // Otherwise: Either the property’s inherited value or its initial value depending on whether the
      // property is inherited or not, respectively, as if the property’s value had been specified as the
      // unset keyword
      BuilderGenerated::ApplyProperty(id, *_state, *valueToApply, unsetValueType());
    }
  }

  void Builder::ApplyCustomProperty(const CSSOMStringAtom &name,
                                    ResolvedCustomProperty &&parsedCustomProperty) noexcept
  {
    auto &style = _state->Style();

    const auto *registeredCustomProperty = Registry(*_state).Get(name);

    auto applyValue = [&](Ref<const CustomProperty> &&valueToApply)
    {
      bool isInherited = !registeredCustomProperty || registeredCustomProperty->Inherits;
      _state->Style().SetCustomPropertyValue(krys::move(valueToApply), isInherited);
    };

    auto applyInitial = [&]
    {
      if (registeredCustomProperty && registeredCustomProperty->InitialValue)
      {
        applyValue(registeredCustomProperty->InitialValue);
        return;
      }
      applyValue(CustomProperty::CreateForGuaranteedInvalid(name));
    };

    auto applyInherit = [&]
    {
      const auto *parentValue = _state->ParentStyle().InheritedCustomProperties().Get(name);
      if (parentValue && !(registeredCustomProperty && !registeredCustomProperty->Inherits))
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
      [&](css::GlobalKeyword keyword)
      {
        ApplyValueType valueType = ApplyValueType::Value;
        bool isRevert = false;
        bool isRevertLayer = false;

        auto isInheritedProperty = [&]
        {
          return registeredCustomProperty ? registeredCustomProperty->Inherits : true;
        };

        auto unsetValueType = [&]
        {
          // https://drafts.csswg.org/css-cascade-4/#inherit-initial
          // The unset CSS-wide keyword acts as either inherit or initial, depending on whether the property
          // is inherited or not.
          return isInheritedProperty() ? ApplyValueType::Inherit : ApplyValueType::Initial;
        };

        switch (keyword)
        {
          case css::GlobalKeyword::Initial: valueType = ApplyValueType::Initial; break;
          case css::GlobalKeyword::Inherit: valueType = ApplyValueType::Inherit; break;
          case css::GlobalKeyword::Unset:   valueType = unsetValueType(); break;
          case css::GlobalKeyword::Revert:
            isRevert = true;
            valueType = unsetValueType();
            break;
          case css::GlobalKeyword::RevertLayer:
            isRevertLayer = true;
            valueType = unsetValueType();
            break;
        }

        if (isRevert || isRevertLayer)
        {
          // In @keyframes, 'revert-layer' rolls back the cascaded value to the author level.
          // We can just not apply the property in order to keep the value from the base style.
          if (isRevertLayer && _state->_isBuildingKeyframeStyle)
          {
            return;
          }

          const auto *rollbackCascade =
            isRevert ? EnsureRollbackCascadeForRevert() : EnsureRollbackCascadeForRevertLayer();

          if (rollbackCascade)
          {
            // With the rollback cascade built, we need to obtain the property and apply it. If the property
            // is not present, then we behave like "unset." Otherwise we apply the property instead of our
            // own.
            if (ApplyRollbackCascadeCustomProperty(*rollbackCascade, name))
            {
              return;
            }
          }
        }

        if (valueType == ApplyValueType::Inherit && !isInheritedProperty())
        {
          style.SetHasExplicitlyInheritedProperties();
        }

        switch (valueType)
        {
          case ApplyValueType::Initial: applyInitial(); break;
          case ApplyValueType::Inherit: applyInherit(); break;
          case ApplyValueType::Value:   krys_debug_assert(false); break;
        }
      },
      [&](Ref<const CustomProperty> &&resolved) { applyValue(krys::move(resolved)); });
  }

  Ref<css::Value> Builder::ResolveInternalAutoBaseFunction(css::Value &value) noexcept
  {
    const auto *autoBase = DynamicDowncast<css::TypedValue<css::specified::InternalAutoBase>>(value);
    if (!autoBase)
    {
      return ShareRef(value);
    }

    auto appearance = _state->Style().Appearance();
    return appearance == css::computed::Appearance::Base
               || appearance == css::computed::Appearance::BaseSelect
             ? autoBase->Get().Base
             : autoBase->Get().Auto;
  }

  Ref<css::Value> Builder::ResolveVariableReferences(css::PropertyId propertyId, css::Value &value) noexcept
  {
    if (!value.HasVariableReferences())
    {
      return ShareRef(value);
    }

    auto variableValue = [&]() -> RefPtr<css::Value>
    {
      if (const auto *substitution = DynamicDowncast<css::PendingSubstitutionValue>(value))
      {
        return substitution->ResolveValue(*this, propertyId);
      }

      const auto &variableReferenceValue = Downcast<css::VariableReferenceValue>(value);
      return variableReferenceValue.ResolveSingleValue(*this, propertyId);
    }();

    // https://drafts.csswg.org/css-variables-2/#invalid-variables
    // ...as if the property’s value had been specified as the unset keyword.
    if (!variableValue || _state->_invalidAtComputedValueTimeProperties.test(ToUnderlying(propertyId)))
    {
      return css::KeywordValue::Create(css::ValueId::Unset);
    }

    return krys::move(variableValue);
  }

  RefPtr<const CustomProperty>
    Builder::ResolveCustomPropertyForContainerQueries(const css::CustomPropertyValue &value) noexcept
  {
    auto resolvedValue = ResolveCustomPropertyValue(const_cast<css::CustomPropertyValue &>(value));
    if (!resolvedValue)
    {
      return CustomProperty::CreateForGuaranteedInvalid(value.Name());
    }

    return krys::SwitchOn(
      *resolvedValue,
      [&](css::GlobalKeyword keyword) -> RefPtr<const CustomProperty>
      {
        const auto &name = value.Name();
        const auto *registered = Registry(*_state).Get(name);
        bool isInherited = !registered || registered->Inherits;

        auto initial = [&]() -> RefPtr<const CustomProperty>
        {
          if (registered)
          {
            return registered->InitialValue;
          }
          return CustomProperty::CreateForGuaranteedInvalid(name);
        };

        auto inherit = [&]() -> RefPtr<const CustomProperty>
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
          case css::GlobalKeyword::Initial: return initial();
          case css::GlobalKeyword::Inherit: return inherit();
          case css::GlobalKeyword::Unset:   return isInherited ? inherit() : initial();
          case css::GlobalKeyword::Revert:
          case css::GlobalKeyword::RevertLayer:
            // https://drafts.csswg.org/css-contain-3/#style-container
            // "Cascade-dependent keywords, such as revert and revert-layer, are invalid as values in a style
            // feature, and cause the container style query to be false."
            return nullptr;
        }
        krys_unreachable();
      },
      [](const Ref<const CustomProperty> &resolvedValue) -> RefPtr<const CustomProperty>
      { return resolvedValue; });
  }

  auto Builder::ResolveCustomPropertyValue(css::CustomPropertyValue &value) noexcept
    -> Maybe<ResolvedCustomProperty>
  {
    const auto &name = value.Name();

    if (auto keyword = value.TryGlobalKeyword())
    {
      return ResolvedCustomProperty {*keyword};
    }

    const auto *registered = Registry(*_state).Get(name);

    auto preResolved = krys::SwitchOn(
      value.Value(),
      [&](const Ref<css::VariableReferenceValue> &) -> Maybe<ResolvedCustomProperty> { return std::nullopt; },
      [&](const Ref<css::VariableData> &data) -> Maybe<ResolvedCustomProperty>
      {
        if (!registered)
        {
          return ResolvedCustomProperty {CustomProperty::CreateForVariableData(name, Ref {data})};
        }
        return std::nullopt;
      },
      [&](css::GlobalKeyword keyword) -> Maybe<ResolvedCustomProperty>
      {
        if (!registered)
        {
          return ResolvedCustomProperty {keyword};
        }
        return std::nullopt;
      });
    if (preResolved)
    {
      return preResolved;
    }

    auto resolvedData = krys::SwitchOn(
      value.Value(),
      [&](const Ref<css::VariableReferenceValue> &variableReferenceValue) -> RefPtr<css::VariableData>
      { return variableReferenceValue->ResolveVariableReferences(*this); },
      [&](const Ref<css::VariableData> &data) -> RefPtr<css::VariableData> { return data; },
      [&](css::GlobalKeyword) -> RefPtr<css::VariableData> { return nullptr; });

    if (!resolvedData)
    {
      return std::nullopt;
    }

    if (!registered)
    {
      // CSS-wide keywords are allowed in var() fallbacks of unregistered properties.
      if (auto keyword = css::PropertyParser::ParseGlobalKeyword(resolvedData->TokenRange()))
      {
        return ResolvedCustomProperty {*keyword};
      }

      Ref<css::VariableData> data = krys::move(resolvedData);
      return ResolvedCustomProperty {CustomProperty::CreateForVariableData(name, krys::move(data))};
    }

    auto dependencies = css::PropertyParser::CollectParsedCustomPropertyValueDependencies(
      registered->Syntax, resolvedData->TokenRange(), resolvedData->Context());

    // https://drafts.css-houdini.org/css-properties-values-api/#dependency-cycles
    bool hasCycles = false;
    bool isFontDependent = false;

    auto checkDependencies = [&](const auto &propertyDependencies)
    {
      for (auto property : propertyDependencies)
      {
        if (_state->_inProgressProperties.test(ToUnderlying(property)))
        {
          _state->_invalidAtComputedValueTimeProperties.set(ToUnderlying(property));
          hasCycles = true;
        }
        if (property == css::PropertyId::FontSize)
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
      return std::nullopt;
    }

    if (isFontDependent)
    {
      _state->UpdateFont();
    }

    return css::PropertyParser::ParseTypedCustomPropertyValue(
      name, registered->Syntax, resolvedData->TokenRange(), *_state, resolvedData->Context());
  }

  const PropertyCascade *Builder::EnsureRollbackCascadeForRevert() noexcept
  {
    auto rollbackOrigin = _state->_currentProperty->Origin;

    switch (rollbackOrigin)
    {
      case PropertyCascade::Origin::PositionFallback:
        // "Similar to the Animation Origin, use of the revert value acts as if the property was part of the
        // Author Origin." https://drafts.csswg.org/css-anchor-position-1/#fallback-rule
      case PropertyCascade::Origin::Author:           rollbackOrigin = PropertyCascade::Origin::User; break;
      case PropertyCascade::Origin::User:             rollbackOrigin = PropertyCascade::Origin::UserAgent; break;
      case PropertyCascade::Origin::UserAgent:        return nullptr;
    }

    auto key = MakeRollbackCascadeKey(rollbackOrigin);
    auto [iterator, isNewEntry] = _rollbackCascades.try_emplace(key);
    if (isNewEntry)
    {
      iterator->second = CreateUnique<const PropertyCascade>(_cascade, rollbackOrigin);
    }
    return iterator->second.get();
  }

  const PropertyCascade *Builder::EnsureRollbackCascadeForRevertLayer() noexcept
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

    auto key = MakeRollbackCascadeKey(property.Origin, property.StyleScopeOrdinal, rollbackLayerPriority);
    auto [iterator, isNewEntry] = _rollbackCascades.try_emplace(key);
    if (isNewEntry)
    {
      iterator->second = CreateUnique<const PropertyCascade>(
        _cascade, property.Origin, property.StyleScopeOrdinal, rollbackLayerPriority);
    }
    return iterator->second.get();
  }

  auto Builder::MakeRollbackCascadeKey(PropertyCascade::Origin cascadeOrigin, ScopeOrdinal scopeOrdinal,
                                       CascadeLayerPriority cascadeLayerPriority) noexcept
    -> RollbackCascadeKey
  {
    return {static_cast<uint32>(cascadeOrigin), static_cast<uint32>(static_cast<int32>(scopeOrdinal)),
            static_cast<uint32>(cascadeLayerPriority)};
  }
}
