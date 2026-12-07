/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2014-2021 Google Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 *
 */

#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"

#define KRYS_SET_STYLE_PROPERTY_BASE(read, value, write)                                                     \
  do                                                                                                         \
  {                                                                                                          \
    if (!CompareEqual(read, value))                                                                          \
    {                                                                                                        \
      write;                                                                                                 \
    }                                                                                                        \
  } while (0)
#define KRYS_SET_STYLE_PROPERTY(read, write, value) KRYS_SET_STYLE_PROPERTY_BASE(read, value, write = value)
#define KRYS_SET(group, variable, value)                                                                     \
  KRYS_SET_STYLE_PROPERTY(group->variable, group.Access().variable, value)
#define KRYS_SET_NESTED(group, parent, variable, value)                                                      \
  KRYS_SET_STYLE_PROPERTY(group->parent->variable, group.Access().parent.Access().variable, value)
#define KRYS_SET_DOUBLY_NESTED(group, grandparent, parent, variable, value)                                  \
  KRYS_SET_STYLE_PROPERTY(group->grandparent->parent->variable,                                              \
                          group.Access().grandparent.Access().parent.Access().variable, value)
#define KRYS_SET_NESTED_STRUCT(group, parent, variable, value)                                               \
  KRYS_SET_STYLE_PROPERTY(group->parent.variable, group.Access().parent.variable, value)
#define KRYS_SET_STYLE_PROPERTY_PAIR(read, write, variable1, value1, variable2, value2)                      \
  do                                                                                                         \
  {                                                                                                          \
    auto &readable = *read;                                                                                  \
    if (!CompareEqual(readable.variable1, value1) || !CompareEqual(readable.variable2, value2))              \
    {                                                                                                        \
      auto &writable = write;                                                                                \
      writable.variable1 = value1;                                                                           \
      writable.variable2 = value2;                                                                           \
    }                                                                                                        \
  } while (0)
#define KRYS_SET_PAIR(group, variable1, value1, variable2, value2)                                           \
  KRYS_SET_STYLE_PROPERTY_PAIR(group, group.Access(), variable1, value1, variable2, value2)
#define KRYS_SET_NESTED_PAIR(group, parent, variable1, value1, variable2, value2)                            \
  KRYS_SET_STYLE_PROPERTY_PAIR(group->parent, group.Access().parent.Access(), variable1, value1, variable2,  \
                               value2)
#define KRYS_SET_DOUBLY_NESTED_PAIR(group, grandparent, parent, variable1, value1, variable2, value2)        \
  KRYS_SET_STYLE_PROPERTY_PAIR(group->grandparent->parent,                                                   \
                               group.Access().grandparent.Access().parent.Access(), variable1, value1,       \
                               variable2, value2)

namespace krys::web::style
{
  template <typename T, typename U>
  KRYS_NODISCARD inline bool CompareEqual(const T &a, const U &b) noexcept
  {
    // Flags stored in integer bit-fields are set from `bool`s.
    if constexpr (SameType<U, bool> && !SameType<T, bool>)
    {
      return static_cast<bool>(a) == b;
    }
    else
    {
      return a == b;
    }
  }

  // MARK: - ComputedStyleBase::NonInheritedFlags

  inline void ComputedStyleBase::NonInheritedFlags::SetHasPseudoStyles(
    EnumSet<web::PseudoElementType> pseudoElementSet) noexcept
  {
    krys_debug_assert(pseudoElementSet);
    krys_debug_assert(pseudoElementSet.ContainsOnly(AllPublicPseudoElementTypes));
    PseudoBits = pseudoElementSet.ToRaw();
  }

  // MARK: - Non-property setters

  inline void ComputedStyleBase::SetUsesViewportUnits() noexcept
  {
    _nonInheritedFlags.UsesViewportUnits = true;
  }

  inline void ComputedStyleBase::SetUsesContainerUnits() noexcept
  {
    _nonInheritedFlags.UsesContainerUnits = true;
  }

  inline void ComputedStyleBase::SetUsesTreeCountingFunctions() noexcept
  {
    _nonInheritedFlags.UseTreeCountingFunctions = true;
  }

  inline void ComputedStyleBase::SetIsLink(bool IsLink) noexcept
  {
    _nonInheritedFlags.IsLink = IsLink;
  }

  inline void ComputedStyleBase::SetEmptyState(bool EmptyState) noexcept
  {
    _nonInheritedFlags.EmptyState = EmptyState;
  }

  inline void ComputedStyleBase::SetFirstChildState() noexcept
  {
    _nonInheritedFlags.FirstChildState = true;
  }

  inline void ComputedStyleBase::SetLastChildState() noexcept
  {
    _nonInheritedFlags.LastChildState = true;
  }

  inline void ComputedStyleBase::SetHasExplicitlyInheritedProperties() noexcept
  {
    _nonInheritedFlags.HasExplicitlyInheritedProperties = true;
  }

  inline void ComputedStyleBase::SetDisallowsFastPathInheritance() noexcept
  {
    _nonInheritedFlags.DisallowsFastPathInheritance = true;
  }

  inline void ComputedStyleBase::SetEffectiveInert(bool effectiveInert) noexcept
  {
    KRYS_SET(_rareInheritedData, EffectiveInert, effectiveInert);
  }

  inline void ComputedStyleBase::SetIsEffectivelyTransparent(bool effectivelyTransparent) noexcept
  {
    KRYS_SET(_rareInheritedData, EffectivelyTransparent, effectivelyTransparent);
  }

  inline void ComputedStyleBase::SetEventListenerRegionTypes(
    EnumSet<EventListenerRegionType> eventListenerTypes) noexcept
  {
    KRYS_SET(_rareInheritedData, EventListenerRegionTypes, eventListenerTypes);
  }

  inline void ComputedStyleBase::SetHasAttrContent() noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, MiscData, HasAttrContent, true);
  }

  inline void ComputedStyleBase::SetHasDisplayAffectedByAnimations() noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, MiscData, HasDisplayAffectedByAnimations, true);
  }

  inline void ComputedStyleBase::SetTransformStyleForcedToFlat(bool b) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, TransformStyleForcedToFlat, static_cast<unsigned>(b));
  }

  inline void ComputedStyleBase::SetUsesAnchorFunctions() noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, UsesAnchorFunctions, true);
  }

  inline void ComputedStyleBase::SetAnchorFunctionScrollCompensatedAxes(EnumSet<BoxAxis> axes) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, AnchorFunctionScrollCompensatedAxes, axes.ToRaw());
  }

  inline void ComputedStyleBase::SetIsPopoverInvoker() noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, IsPopoverInvoker, true);
  }

  inline void ComputedStyleBase::SetNativeAppearanceDisabled(bool value) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, NativeAppearanceDisabled, value);
  }

  inline void ComputedStyleBase::SetIsForceHidden() noexcept
  {
    KRYS_SET(_rareInheritedData, IsForceHidden, true);
  }

  inline void ComputedStyleBase::SetAutoRevealsWhenFound() noexcept
  {
    KRYS_SET(_rareInheritedData, AutoRevealsWhenFound, true);
  }

  inline void ComputedStyleBase::SetLineBoxSizing(web::LineBoxSizing value) noexcept
  {
    KRYS_SET(_rareInheritedData, LineBoxSizing, static_cast<unsigned>(value));
  }

  inline void ComputedStyleBase::SetInsideSubmitButton(bool value) noexcept
  {
    KRYS_SET(_rareInheritedData, InsideSubmitButton, value);
  }

  inline void ComputedStyleBase::SetUsedPositionOptionIndex(Maybe<size_t> index) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, UsedPositionOptionIndex, index);
  }

  inline void ComputedStyleBase::SetEffectiveDisplay(css::computed::Display EffectiveDisplay) noexcept
  {
    _nonInheritedFlags.EffectiveDisplay = static_cast<unsigned>(EffectiveDisplay);
  }

  inline void ComputedStyleBase::SetUsedAppearance(css::computed::Appearance a) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, MiscData, UsedAppearance, static_cast<unsigned>(a));
  }

  inline void ComputedStyleBase::SetUsedContentVisibility(
    css::computed::ContentVisibility usedContentVisibility) noexcept
  {
    KRYS_SET(_rareInheritedData, UsedContentVisibility, static_cast<unsigned>(usedContentVisibility));
  }

  inline void ComputedStyleBase::SetUsedTouchAction(css::computed::TouchAction touchAction) noexcept
  {
    KRYS_SET(_rareInheritedData, UsedTouchAction, touchAction);
  }

  inline void ComputedStyleBase::SetUsedZIndex(css::computed::ZIndex index) noexcept
  {
    KRYS_SET_NESTED_PAIR(_nonInheritedData, BoxData, HasAutoUsedZIndex, static_cast<uint8>(index._isAuto),
                         UsedZIndexValue, index._value);
  }

  // MARK: - Pseudo element/style

  inline void ComputedStyleBase::SetHasPseudoStyles(EnumSet<PseudoElementType> set) noexcept
  {
    _nonInheritedFlags.SetHasPseudoStyles(set);
  }

  inline void
    ComputedStyleBase::SetPseudoElementIdentifier(Maybe<PseudoElementIdentifier> &&identifier) noexcept
  {
    if (identifier)
    {
      _nonInheritedFlags.PseudoElementType = ToUnderlying(identifier->Type) + 1;
      KRYS_SET_NESTED(_nonInheritedData, RareData, PseudoElementNameArgument,
                      krys::move(identifier->NameArgument));
    }
    else
    {
      _nonInheritedFlags.PseudoElementType = 0;
      KRYS_SET_NESTED(_nonInheritedData, RareData, PseudoElementNameArgument, null);
    }
  }

  // MARK: - Zoom

  inline void ComputedStyleBase::SetEvaluationTimeZoomEnabled(bool value) noexcept
  {
    KRYS_SET(_rareInheritedData, EvaluationTimeZoomEnabled, value);
  }

  inline void ComputedStyleBase::SetDeviceScaleFactor(float value) noexcept
  {
    KRYS_SET(_rareInheritedData, DeviceScaleFactor, value);
  }

  inline void ComputedStyleBase::SetUseSVGZoomRulesForLength(bool value) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, UseSVGZoomRulesForLength, value);
  }

  inline bool ComputedStyleBase::SetUsedZoom(float zoomLevel) noexcept
  {
    if (CompareEqual(_rareInheritedData->UsedZoom, zoomLevel))
    {
      return false;
    }
    _rareInheritedData.Access().UsedZoom = zoomLevel;
    return true;
  }

  // MARK: - Aggregates

  inline css::computed::Animations &ComputedStyleBase::EnsureAnimations()
  {
    return _nonInheritedData.Access().MiscData.Access().Animations.Access();
  }

  inline css::computed::Transitions &ComputedStyleBase::EnsureTransitions()
  {
    return _nonInheritedData.Access().MiscData.Access().Transitions.Access();
  }

  inline css::computed::BackgroundLayers &ComputedStyleBase::EnsureBackgroundLayers()
  {
    return _nonInheritedData.Access().BackgroundData.Access().Background.Access();
  }

  inline css::computed::MaskLayers &ComputedStyleBase::EnsureMaskLayers()
  {
    return _nonInheritedData.Access().MiscData.Access().Mask.Access();
  }

  inline void ComputedStyleBase::SetBackgroundLayers(css::computed::BackgroundLayers &&layers) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, BackgroundData, Background, krys::move(layers));
  }

  inline void ComputedStyleBase::SetMaskLayers(css::computed::MaskLayers &&layers) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, MiscData, Mask, krys::move(layers));
  }

  inline void ComputedStyleBase::SetMaskBorder(css::computed::MaskBorder &&image) noexcept
  {
    KRYS_SET_DOUBLY_NESTED(_nonInheritedData, RareData, MaskBorder, MaskBorder, krys::move(image));
  }

  inline void ComputedStyleBase::SetBorderImage(css::computed::BorderImage &&image) noexcept
  {
    KRYS_SET_DOUBLY_NESTED(_nonInheritedData, SurroundData, Border.BorderImage, BorderImage,
                           krys::move(image));
  }

  inline void ComputedStyleBase::SetPerspectiveOrigin(css::computed::PerspectiveOrigin &&origin) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, RareData, PerspectiveOrigin, krys::move(origin));
  }

  inline void ComputedStyleBase::SetTransformOrigin(css::computed::TransformOrigin &&origin) noexcept
  {
    KRYS_SET_DOUBLY_NESTED(_nonInheritedData, MiscData, Transform, Origin, krys::move(origin));
  }

  inline void ComputedStyleBase::SetInsetBox(css::computed::InsetBox &&box) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Inset, krys::move(box));
  }

  inline void ComputedStyleBase::SetMarginBox(css::computed::MarginBox &&box) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Margin, krys::move(box));
  }

  inline void ComputedStyleBase::SetPaddingBox(css::computed::PaddingBox &&box) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Padding, krys::move(box));
  }

  inline void ComputedStyleBase::SetBorderRadius(css::computed::BorderRadiusValue &&size) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Border.TopLeftRadius(), size);
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Border.TopRightRadius(), size);
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Border.BottomLeftRadius(), size);
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Border.BottomRightRadius(), krys::move(size));
  }

  void ComputedStyleBase::SetBorderTop(BorderValue &&value) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Border.Edges.Top(), krys::move(value));
  }

  void ComputedStyleBase::SetBorderRight(BorderValue &&value) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Border.Edges.Right(), krys::move(value));
  }

  void ComputedStyleBase::SetBorderBottom(BorderValue &&value) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Border.Edges.Bottom(), krys::move(value));
  }

  void ComputedStyleBase::SetBorderLeft(BorderValue &&value) noexcept
  {
    KRYS_SET_NESTED(_nonInheritedData, SurroundData, Border.Edges.Left(), krys::move(value));
  }

  // MARK: - Properties/descriptors that are not yet generated

  // FIXME: Support descriptors

  // FIXME: Add a type that encapsulates both caretColor() and hasAutoCaretColor().

  inline void ComputedStyleBase::SetCaretColor(css::computed::Color &&color) noexcept
  {
    KRYS_SET_PAIR(_rareInheritedData, CaretColor, krys::move(color), HasAutoCaretColor, false);
  }

  inline void ComputedStyleBase::SetHasAutoCaretColor() noexcept
  {
    KRYS_SET_PAIR(_rareInheritedData, HasAutoCaretColor, true, CaretColor,
                  css::computed::Color::GetCurrentColor());
  }
}

#undef KRYS_SET
#undef KRYS_SET_DOUBLY_NESTED
#undef KRYS_SET_DOUBLY_NESTED_PAIR
#undef KRYS_SET_NESTED
#undef KRYS_SET_NESTED_PAIR
#undef KRYS_SET_NESTED_STRUCT
#undef KRYS_SET_PAIR
#undef KRYS_SET_STYLE_PROPERTY
#undef KRYS_SET_STYLE_PROPERTY_BASE
#undef KRYS_SET_STYLE_PROPERTY_PAIR
