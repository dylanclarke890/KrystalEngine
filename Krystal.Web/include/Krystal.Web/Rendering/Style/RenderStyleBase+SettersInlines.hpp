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

#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleBase+GettersInlines.hpp"

namespace krys::web
{
  // MARK: - Non-property setters

  inline void RenderStyleBase::SetUsesViewportUnits() noexcept
  {
    _computedStyle.SetUsesViewportUnits();
  }

  inline void RenderStyleBase::SetUsesContainerUnits() noexcept
  {
    _computedStyle.SetUsesContainerUnits();
  }

  inline void RenderStyleBase::SetUsesTreeCountingFunctions() noexcept
  {
    _computedStyle.SetUsesTreeCountingFunctions();
  }

  inline void RenderStyleBase::SetIsLink(bool isLink) noexcept
  {
    _computedStyle.SetIsLink(isLink);
  }

  inline void RenderStyleBase::SetEmptyState(bool emptyState) noexcept
  {
    _computedStyle.SetEmptyState(emptyState);
  }

  inline void RenderStyleBase::SetFirstChildState() noexcept
  {
    _computedStyle.SetFirstChildState();
  }

  inline void RenderStyleBase::SetLastChildState() noexcept
  {
    _computedStyle.SetLastChildState();
  }

  inline void RenderStyleBase::SetHasExplicitlyInheritedProperties() noexcept
  {
    _computedStyle.SetHasExplicitlyInheritedProperties();
  }

  inline void RenderStyleBase::SetDisallowsFastPathInheritance() noexcept
  {
    _computedStyle.SetDisallowsFastPathInheritance();
  }

  inline void RenderStyleBase::SetEffectiveInert(bool effectiveInert) noexcept
  {
    _computedStyle.SetEffectiveInert(effectiveInert);
  }

  inline void RenderStyleBase::SetIsEffectivelyTransparent(bool effectivelyTransparent) noexcept
  {
    _computedStyle.SetIsEffectivelyTransparent(effectivelyTransparent);
  }

  inline void
    RenderStyleBase::SetEventListenerRegionTypes(EnumSet<EventListenerRegionType> eventListenerTypes) noexcept
  {
    _computedStyle.SetEventListenerRegionTypes(eventListenerTypes);
  }

  inline void RenderStyleBase::SetHasAttrContent() noexcept
  {
    _computedStyle.SetHasAttrContent();
  }

  inline void RenderStyleBase::SetHasDisplayAffectedByAnimations() noexcept
  {
    _computedStyle.SetHasDisplayAffectedByAnimations();
  }

  inline void RenderStyleBase::SetTransformStyleForcedToFlat(bool value) noexcept
  {
    _computedStyle.SetTransformStyleForcedToFlat(value);
  }

  inline void RenderStyleBase::SetUsesAnchorFunctions() noexcept
  {
    _computedStyle.SetUsesAnchorFunctions();
  }

  inline void RenderStyleBase::SetAnchorFunctionScrollCompensatedAxes(EnumSet<BoxAxis> axes) noexcept
  {
    _computedStyle.SetAnchorFunctionScrollCompensatedAxes(axes);
  }

  inline void RenderStyleBase::SetIsPopoverInvoker() noexcept
  {
    _computedStyle.SetIsPopoverInvoker();
  }

  inline void RenderStyleBase::SetNativeAppearanceDisabled(bool value) noexcept
  {
    _computedStyle.SetNativeAppearanceDisabled(value);
  }

  inline void RenderStyleBase::SetIsForceHidden() noexcept
  {
    _computedStyle.SetIsForceHidden();
  }

  inline void RenderStyleBase::SetAutoRevealsWhenFound() noexcept
  {
    _computedStyle.SetAutoRevealsWhenFound();
  }

  inline void RenderStyleBase::SetLineBoxSizing(web::LineBoxSizing value) noexcept
  {
    _computedStyle.SetLineBoxSizing(value);
  }

  inline void RenderStyleBase::SetInsideSubmitButton(bool value) noexcept
  {
    _computedStyle.SetInsideSubmitButton(value);
  }

  inline void RenderStyleBase::SetUsedPositionOptionIndex(Maybe<size_t> index) noexcept
  {
    _computedStyle.SetUsedPositionOptionIndex(index);
  }

  inline void RenderStyleBase::SetEffectiveDisplay(css::computed::Display effectiveDisplay) noexcept
  {
    _computedStyle.SetEffectiveDisplay(effectiveDisplay);
  }

  // MARK: - Cache used values

  inline void RenderStyleBase::SetUsedAppearance(css::computed::Appearance appearance) noexcept
  {
    _computedStyle.SetUsedAppearance(appearance);
  }

  inline void RenderStyleBase::SetUsedTouchAction(css::computed::TouchAction touchAction) noexcept
  {
    _computedStyle.SetUsedTouchAction(touchAction);
  }

  inline void
    RenderStyleBase::SetUsedContentVisibility(css::computed::ContentVisibility usedContentVisibility) noexcept
  {
    _computedStyle.SetUsedContentVisibility(usedContentVisibility);
  }

  inline void RenderStyleBase::SetUsedZIndex(css::computed::ZIndex index) noexcept
  {
    _computedStyle.SetUsedZIndex(index);
  }

  // MARK: - Pseudo element/style

  inline void RenderStyleBase::SetHasPseudoStyles(EnumSet<PseudoElementType> set) noexcept
  {
    _computedStyle.SetHasPseudoStyles(set);
  }

  inline void
    RenderStyleBase::SetPseudoElementIdentifier(Maybe<style::PseudoElementIdentifier> &&identifier) noexcept
  {
    _computedStyle.SetPseudoElementIdentifier(krys::move(identifier));
  }

  inline RenderStyle *RenderStyleBase::AddCachedPseudoStyle(UniquePtr<RenderStyle> pseudo) noexcept
  {
    return _computedStyle.AddCachedPseudoStyle(krys::move(pseudo));
  }

  // MARK: - Custom properties

  inline void RenderStyleBase::SetCustomPropertyValue(Ref<const style::CustomProperty> &&value,
                                                      bool isInherited) noexcept
  {
    _computedStyle.SetCustomPropertyValue(krys::move(value), isInherited);
  }

  // MARK: - Fonts

  inline void RenderStyleBase::SetLetterSpacingFromAnimation(css::computed::LetterSpacing value) noexcept
  {
    _computedStyle.SetLetterSpacingFromAnimation(krys::move(value));
  }

  inline void RenderStyleBase::SetWordSpacingFromAnimation(css::computed::WordSpacing value) noexcept
  {
    _computedStyle.SetWordSpacingFromAnimation(krys::move(value));
  }

  // MARK: - Zoom

  inline void RenderStyleBase::SetEvaluationTimeZoomEnabled(bool value) noexcept
  {
    _computedStyle.SetEvaluationTimeZoomEnabled(value);
  }

  inline void RenderStyleBase::SetDeviceScaleFactor(float value) noexcept
  {
    _computedStyle.SetDeviceScaleFactor(value);
  }

  inline void RenderStyleBase::SetUseSVGZoomRulesForLength(bool value) noexcept
  {
    _computedStyle.SetUseSVGZoomRulesForLength(value);
  }

  inline bool RenderStyleBase::SetUsedZoom(float zoomLevel) noexcept
  {
    return _computedStyle.SetUsedZoom(zoomLevel);
  }

  // MARK: - Aggregates

  inline css::computed::Animations &RenderStyleBase::EnsureAnimations() noexcept
  {
    return _computedStyle.EnsureAnimations();
  }

  inline css::computed::Transitions &RenderStyleBase::EnsureTransitions() noexcept
  {
    return _computedStyle.EnsureTransitions();
  }

  inline css::computed::BackgroundLayers &RenderStyleBase::EnsureBackgroundLayers() noexcept
  {
    return _computedStyle.EnsureBackgroundLayers();
  }

  inline css::computed::MaskLayers &RenderStyleBase::EnsureMaskLayers() noexcept
  {
    return _computedStyle.EnsureMaskLayers();
  }

  inline void RenderStyleBase::SetBackgroundLayers(css::computed::BackgroundLayers &&layers) noexcept
  {
    _computedStyle.SetBackgroundLayers(krys::move(layers));
  }

  inline void RenderStyleBase::SetMaskLayers(css::computed::MaskLayers &&layers) noexcept
  {
    _computedStyle.SetMaskLayers(krys::move(layers));
  }

  inline void RenderStyleBase::SetMaskBorder(css::computed::MaskBorder &&image) noexcept
  {
    _computedStyle.SetMaskBorder(krys::move(image));
  }

  inline void RenderStyleBase::SetBorderImage(css::computed::BorderImage &&image) noexcept
  {
    _computedStyle.SetBorderImage(krys::move(image));
  }

  inline void RenderStyleBase::SetPerspectiveOrigin(css::computed::PerspectiveOrigin &&origin) noexcept
  {
    _computedStyle.SetPerspectiveOrigin(krys::move(origin));
  }

  inline void RenderStyleBase::SetTransformOrigin(css::computed::TransformOrigin &&origin) noexcept
  {
    _computedStyle.SetTransformOrigin(krys::move(origin));
  }

  inline void RenderStyleBase::SetInsetBox(css::computed::InsetBox &&box) noexcept
  {
    _computedStyle.SetInsetBox(krys::move(box));
  }

  inline void RenderStyleBase::SetMarginBox(css::computed::MarginBox &&box) noexcept
  {
    _computedStyle.SetMarginBox(krys::move(box));
  }

  inline void RenderStyleBase::SetPaddingBox(css::computed::PaddingBox &&box) noexcept
  {
    _computedStyle.SetPaddingBox(krys::move(box));
  }

  inline void RenderStyleBase::SetBorderRadius(css::computed::BorderRadiusValue &&size) noexcept
  {
    _computedStyle.SetBorderRadius(krys::move(size));
  }

  inline void RenderStyleBase::SetBorderTop(BorderValue &&value) noexcept
  {
    _computedStyle.SetBorderTop(krys::move(value));
  }

  inline void RenderStyleBase::SetBorderRight(BorderValue &&value) noexcept
  {
    _computedStyle.SetBorderRight(krys::move(value));
  }

  inline void RenderStyleBase::SetBorderBottom(BorderValue &&value) noexcept
  {
    _computedStyle.SetBorderBottom(krys::move(value));
  }

  inline void RenderStyleBase::SetBorderLeft(BorderValue &&value) noexcept
  {
    _computedStyle.SetBorderLeft(krys::move(value));
  }

  // MARK: - Properties/descriptors that are not yet generated

  // FIXME: Support descriptors

  // FIXME: Add a type that encapsulates both caretColor() and hasAutoCaretColor().

  inline void RenderStyleBase::SetCaretColor(css::computed::Color &&color) noexcept
  {
    _computedStyle.SetCaretColor(krys::move(color));
  }

  inline void RenderStyleBase::SetHasAutoCaretColor() noexcept
  {
    _computedStyle.SetHasAutoCaretColor();
  }
}
