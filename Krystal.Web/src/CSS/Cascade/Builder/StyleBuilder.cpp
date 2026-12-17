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
    KRYS_NODISCARD const StyleProperties *
      PositionTryFallbackProperties(const StyleBuilderContext &context) noexcept
    {
      return context.PositionTryFallback ? context.PositionTryFallback->Properties.get() : nullptr;
    }

    /// @brief How `initial`, `inherit` or `unset` applies to a property that @p isInherited or not.
    KRYS_NODISCARD ApplyValueType ValueTypeOf(GlobalKeyword keyword, bool isInherited) noexcept
    {
      bool inherits = keyword == GlobalKeyword::Inherit || (keyword == GlobalKeyword::Unset && isInherited);
      return inherits ? ApplyValueType::Inherit : ApplyValueType::Initial;
    }
  }

  StyleBuilder::StyleBuilder(ComputedStyle &style, StyleBuilderContext &&context,
                             const MatchResult &matchResult,
                             PropertyCascade::IncludedProperties &&includedProperties,
                             const HashSet<AnimatableCSSProperty> *animatedProperties,
                             const HashSet<AnimatableCSSProperty> *transitioningProperties) noexcept
      : _cascade(matchResult, krys::move(includedProperties), animatedProperties,
                 PositionTryFallbackProperties(context), transitioningProperties),
        _state(CreateUnique<StyleBuilderState>(style, krys::move(context))), _values(*_state, _cascade)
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
    _values.ResolveCustomProperties();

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
      ApplyProperty(id, _cascade.LogicalGroupProperty(id));
    }
  }

  void StyleBuilder::ApplyProperties(PropertyId first, PropertyId last) noexcept
  {
    for (auto i = ToUnderlying(first); i <= ToUnderlying(last); ++i)
    {
      auto id = static_cast<PropertyId>(i);
      if (_cascade.HasNormalProperty(id))
      {
        ApplyProperty(id, _cascade.NormalProperty(id));
      }
    }
  }

  void StyleBuilder::ApplyProperty(PropertyId declaredId, const PropertyCascade::Property &property) noexcept
  {
    krys_debug_assert_msg(!css::IsShorthand(declaredId), "Shorthands are expanded when they're parsed");
    krys_debug_assert_msg(declaredId != PropertyId::Custom, "ValueResolver applies custom properties");

    SetForScope current(_state->_currentProperty, &property);
    auto &style = _state->Style();

    const auto *declaration = &ResolveInternalAutoBase(*property.Declaration);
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
    if (const auto &fallback = _state->GetPositionTryFallback())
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
      ApplyLonghand(id, *_state, *declaration, ApplyValueType::Value);
      if (_state->IsCurrentPropertyInvalidAtComputedValueTime())
      {
        // @see https://drafts.csswg.org/css-variables-2/#invalid-variables
        ApplyLonghand(id, *_state, *declaration, ValueTypeOf(GlobalKeyword::Unset, isInherited));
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
      ApplyLonghand(id, *_state, *declaration, ValueTypeOf(GlobalKeyword::Unset, isInherited));
      return;
    }

    if (keyword == GlobalKeyword::Inherit && !isInherited)
    {
      style.SetHasExplicitlyInheritedProperties();
    }
    ApplyLonghand(id, *_state, *declaration, ValueTypeOf(keyword, isInherited));
    DisableNativeAppearanceFor(id, property.Origin);
  }

  void StyleBuilder::DisableNativeAppearanceFor(PropertyId id, PropertyCascade::Origin origin) noexcept
  {
    const auto *element = _state->GetElement();
    if (origin == PropertyCascade::Origin::Author && element && used::ReplacesNativeAppearance(id, *element))
    {
      _state->Style().SetNativeAppearanceDisabled(true);
    }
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
}
