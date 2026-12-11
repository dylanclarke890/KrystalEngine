/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase.hpp"

#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Css/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Css/Borders/Computed/BorderImage.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBackgroundData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBoxData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleMultiColData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleRareInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleRareNonInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleSurroundData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleTransformData.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontPalette.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontStyle.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontVariantEastAsian.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontVariantLigatures.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontVariantNumeric.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontWidth.hpp"
#include "Krystal.Web/Css/Grid/GridTrackSizingDirection.hpp"
#include "Krystal.Web/Css/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Web/Css/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/Css/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/Css/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/Css/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/Css/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Rendering/Style/StyleBackdropFilterData.hpp"
#include "Krystal.Web/Rendering/Style/StyleBorderImageData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFilterData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFlexibleBoxData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFontData.hpp"
#include "Krystal.Web/Rendering/Style/StyleGridData.hpp"
#include "Krystal.Web/Rendering/Style/StyleGridItemData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMaskBorderData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMiscNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleNonInheritedData.hpp"

namespace krys::web::css
{
  // MARK: - ComputedStyleBase::NonInheritedFlags

  inline bool
    ComputedStyleBase::NonInheritedFlags::HasPseudoStyle(web::PseudoElementType pseudo) const noexcept
  {
    krys_debug_assert(AllPublicPseudoElementTypes.contains(pseudo));
    return EnumSet<web::PseudoElementType>::FromRaw(PseudoBits).contains(pseudo);
  }

  inline bool ComputedStyleBase::NonInheritedFlags::HasAnyPublicPseudoStyles() const noexcept
  {
    return !!PseudoBits;
  }

  // MARK: - Non-property getters

  inline bool ComputedStyleBase::UsesViewportUnits() const noexcept
  {
    return _nonInheritedFlags.UsesViewportUnits;
  }

  inline bool ComputedStyleBase::UsesContainerUnits() const noexcept
  {
    return _nonInheritedFlags.UsesContainerUnits;
  }

  inline bool ComputedStyleBase::UseTreeCountingFunctions() const noexcept
  {
    return _nonInheritedFlags.UseTreeCountingFunctions;
  }

  inline bool ComputedStyleBase::IsLink() const noexcept
  {
    return _nonInheritedFlags.IsLink;
  }

  inline bool ComputedStyleBase::EmptyState() const noexcept
  {
    return _nonInheritedFlags.EmptyState;
  }

  inline bool ComputedStyleBase::FirstChildState() const noexcept
  {
    return _nonInheritedFlags.FirstChildState;
  }

  inline bool ComputedStyleBase::LastChildState() const noexcept
  {
    return _nonInheritedFlags.LastChildState;
  }

  inline bool ComputedStyleBase::HasExplicitlyInheritedProperties() const noexcept
  {
    return _nonInheritedFlags.HasExplicitlyInheritedProperties;
  }

  inline bool ComputedStyleBase::DisallowsFastPathInheritance() const noexcept
  {
    return _nonInheritedFlags.DisallowsFastPathInheritance;
  }

  inline bool ComputedStyleBase::EffectiveInert() const noexcept
  {
    return _rareInheritedData->EffectiveInert;
  }

  inline bool ComputedStyleBase::IsEffectivelyTransparent() const noexcept
  {
    return _rareInheritedData->EffectivelyTransparent;
  }

  inline web::LineBoxSizing ComputedStyleBase::LineBoxSizing() const noexcept
  {
    return static_cast<web::LineBoxSizing>(_rareInheritedData->LineBoxSizing);
  }

  inline bool ComputedStyleBase::InsideSubmitButton() const noexcept
  {
    return _rareInheritedData->InsideSubmitButton;
  }

  inline bool ComputedStyleBase::IsInSubtreeWithBlendMode() const noexcept
  {
    return _rareInheritedData->IsInSubtreeWithBlendMode;
  }

  inline bool ComputedStyleBase::IsForceHidden() const noexcept
  {
    return _rareInheritedData->IsForceHidden;
  }

  inline bool ComputedStyleBase::HasDisplayAffectedByAnimations() const noexcept
  {
    return _nonInheritedData->MiscData->HasDisplayAffectedByAnimations;
  }

  inline bool ComputedStyleBase::TransformStyleForcedToFlat() const noexcept
  {
    return static_cast<bool>(_nonInheritedData->RareData->TransformStyleForcedToFlat);
  }

  inline bool ComputedStyleBase::UsesAnchorFunctions() const noexcept
  {
    return _nonInheritedData->RareData->UsesAnchorFunctions;
  }

  inline EnumSet<BoxAxis> ComputedStyleBase::AnchorFunctionScrollCompensatedAxes() const noexcept
  {
    return EnumSet<BoxAxis>::FromRaw(_nonInheritedData->RareData->AnchorFunctionScrollCompensatedAxes);
  }

  inline bool ComputedStyleBase::IsPopoverInvoker() const noexcept
  {
    return _nonInheritedData->RareData->IsPopoverInvoker;
  }

  inline bool ComputedStyleBase::AutoRevealsWhenFound() const noexcept
  {
    return _rareInheritedData->AutoRevealsWhenFound;
  }

  inline bool ComputedStyleBase::NativeAppearanceDisabled() const noexcept
  {
    return _nonInheritedData->RareData->NativeAppearanceDisabled;
  }

  inline EnumSet<EventListenerRegionType> ComputedStyleBase::EventListenerRegionTypes() const noexcept
  {
    return _rareInheritedData->EventListenerRegionTypes;
  }

  inline bool ComputedStyleBase::HasAttrContent() const noexcept
  {
    return _nonInheritedData->MiscData->HasAttrContent;
  }

  inline Maybe<size_t> ComputedStyleBase::UsedPositionOptionIndex() const noexcept
  {
    return _nonInheritedData->RareData->UsedPositionOptionIndex;
  }

  constexpr inline computed::Display ComputedStyleBase::OriginalDisplay() const noexcept
  {
    return static_cast<computed::Display>(_nonInheritedFlags.OriginalDisplay);
  }

  inline computed::Display ComputedStyleBase::EffectiveDisplay() const noexcept
  {
    return static_cast<computed::Display>(_nonInheritedFlags.EffectiveDisplay);
  }

  inline computed::Appearance ComputedStyleBase::UsedAppearance() const noexcept
  {
    return static_cast<computed::Appearance>(_nonInheritedData->MiscData->UsedAppearance);
  }

  inline computed::ContentVisibility ComputedStyleBase::UsedContentVisibility() const noexcept
  {
    return static_cast<computed::ContentVisibility>(_rareInheritedData->UsedContentVisibility);
  }

  inline computed::TouchAction ComputedStyleBase::UsedTouchAction() const noexcept
  {
    return _rareInheritedData->UsedTouchAction;
  }

  inline computed::ZIndex ComputedStyleBase::UsedZIndex() const noexcept
  {
    return _nonInheritedData->BoxData->UsedZIndex;
  }

  inline Maybe<PseudoElementType> ComputedStyleBase::GetPseudoElementType() const noexcept
  {
    return _nonInheritedFlags.PseudoElementType
             ? Maybe(static_cast<web::PseudoElementType>(_nonInheritedFlags.PseudoElementType - 1))
             : null;
  }

  inline const CSSOMStringAtom &ComputedStyleBase::PseudoElementNameArgument() const noexcept
  {
    return _nonInheritedData->RareData->PseudoElementNameArgument;
  }

  inline bool ComputedStyleBase::HasPseudoStyle(PseudoElementType pseudo) const noexcept
  {
    return _nonInheritedFlags.HasPseudoStyle(pseudo);
  }

  inline bool ComputedStyleBase::HasAnyPublicPseudoStyles() const noexcept
  {
    return _nonInheritedFlags.HasAnyPublicPseudoStyles();
  }

  // MARK: - Custom properties

  inline const CustomPropertyData &ComputedStyleBase::InheritedCustomProperties() const noexcept
  {
    return *_rareInheritedData->CustomProperties;
  }

  inline const CustomPropertyData &ComputedStyleBase::NonInheritedCustomProperties() const noexcept
  {
    return *_nonInheritedData->RareData->CustomProperties;
  }

  // MARK: - Zoom

  inline float ComputedStyleBase::DeviceScaleFactor() const noexcept
  {
    return _rareInheritedData->DeviceScaleFactor;
  }

  inline bool ComputedStyleBase::UseSVGZoomRulesForLength() const noexcept
  {
    return _nonInheritedData->RareData->UseSVGZoomRulesForLength;
  }

  inline float ComputedStyleBase::UsedZoom() const noexcept
  {
    return _rareInheritedData->UsedZoom;
  }

  inline ZoomFactor ComputedStyleBase::UsedZoomForLength() const noexcept
  {
    return ZoomFactor(UseSVGZoomRulesForLength() ? 1.0f : UsedZoom(), DeviceScaleFactor());
  }

  // MARK: - Fonts

  inline const FontCascade &ComputedStyleBase::GetFontCascade() const noexcept
  {
    return _inheritedData->FontData->FontCascade;
  }

  inline computed::ContentLanguage ComputedStyleBase::ComputedLocale() const noexcept
  {
    return GetFontDescription().Locale.Computed();
  }

  inline float ComputedStyleBase::UsedLetterSpacing() const noexcept
  {
    return GetFontCascade().LetterSpacing();
  }

  inline float ComputedStyleBase::UsedWordSpacing() const noexcept
  {
    return GetFontCascade().WordSpacing();
  }

  // MARK: - Aggregates

  inline const computed::InsetBox &ComputedStyleBase::GetInsetBox() const noexcept
  {
    return _nonInheritedData->SurroundData->Inset;
  }

  inline const computed::MarginBox &ComputedStyleBase::GetMarginBox() const noexcept
  {
    return _nonInheritedData->SurroundData->Margin;
  }

  inline const computed::PaddingBox &ComputedStyleBase::GetPaddingBox() const noexcept
  {
    return _nonInheritedData->SurroundData->Padding;
  }

  inline const computed::ScrollMarginBox &ComputedStyleBase::GetScrollMarginBox() const noexcept
  {
    return _nonInheritedData->RareData->ScrollMargin;
  }

  inline const computed::ScrollPaddingBox &ComputedStyleBase::GetScrollPaddingBox() const noexcept
  {
    return _nonInheritedData->RareData->ScrollPadding;
  }

  inline const computed::ScrollTimelines &ComputedStyleBase::GetScrollTimelines() const noexcept
  {
    return _nonInheritedData->RareData->ScrollTimelines;
  }

  inline const computed::ViewTimelines &ComputedStyleBase::GetViewTimelines() const noexcept
  {
    return _nonInheritedData->RareData->ViewTimelines;
  }

  inline const computed::Animations &ComputedStyleBase::Animations() const noexcept
  {
    return _nonInheritedData->MiscData->Animations;
  }

  inline const computed::Transitions &ComputedStyleBase::Transitions() const noexcept
  {
    return _nonInheritedData->MiscData->Transitions;
  }

  inline const computed::BackgroundLayers &ComputedStyleBase::BackgroundLayers() const noexcept
  {
    return _nonInheritedData->BackgroundData->Background;
  }

  inline const computed::MaskLayers &ComputedStyleBase::MaskLayers() const noexcept
  {
    return _nonInheritedData->MiscData->Mask;
  }

  inline const computed::MaskBorder &ComputedStyleBase::MaskBorder() const noexcept
  {
    return _nonInheritedData->RareData->MaskBorder->MaskBorder;
  }

  inline const computed::BorderImage &ComputedStyleBase::BorderImage() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderImage->BorderImage;
  }

  inline const computed::TransformOrigin &ComputedStyleBase::TransformOrigin() const noexcept
  {
    return _nonInheritedData->MiscData->Transform->Origin;
  }

  inline const computed::PerspectiveOrigin &ComputedStyleBase::PerspectiveOrigin() const noexcept
  {
    return _nonInheritedData->RareData->PerspectiveOrigin;
  }

  inline computed::LineWidthBox ComputedStyleBase::BorderWidth() const noexcept
  {
    return {BorderTop().ComputedWidth(), BorderRight().ComputedWidth(), BorderBottom().ComputedWidth(),
            BorderLeft().ComputedWidth()};
  }

  inline const computed::BorderRadius &ComputedStyleBase::BorderRadii() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderRadii;
  }

  inline bool ComputedStyleBase::BorderEqual(const ComputedStyleBase &other) const noexcept
  {
    const auto &a = *_nonInheritedData->SurroundData;
    const auto &b = *other._nonInheritedData->SurroundData;
    return a.BorderTop == b.BorderTop && a.BorderRight == b.BorderRight && a.BorderBottom == b.BorderBottom
           && a.BorderLeft == b.BorderLeft && a.BorderRadii == b.BorderRadii
           && a.CornerShapes == b.CornerShapes && a.BorderImage == b.BorderImage;
  }

  inline const computed::BorderSide &ComputedStyleBase::BorderBottom() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderBottom;
  }

  inline const computed::BorderSide &ComputedStyleBase::BorderLeft() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderLeft;
  }

  inline const computed::BorderSide &ComputedStyleBase::BorderRight() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderRight;
  }

  inline const computed::BorderSide &ComputedStyleBase::BorderTop() const noexcept
  {
    return _nonInheritedData->SurroundData->BorderTop;
  }

  // MARK: - Properties/descriptors that are not yet generated

  inline computed::CursorType ComputedStyleBase::GetCursorType() const noexcept
  {
    return static_cast<computed::CursorType>(_inheritedFlags.CursorType);
  }

  // FIXME: Support descriptors
}
