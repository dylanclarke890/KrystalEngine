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

#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyleBase.hpp"

#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Css/Modules/Borders/Computed/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontPalette.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontStyle.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantAlternates.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantEastAsian.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantLigatures.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantNumeric.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Computed/FontWidth.hpp"
#include "Krystal.Web/Css/Modules/Grid/GridTrackSizingDirection.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Rendering/Style/StyleBackdropFilterData.hpp"
#include "Krystal.Web/Rendering/Style/StyleBackgroundData.hpp"
#include "Krystal.Web/Rendering/Style/StyleBorderImageData.hpp"
#include "Krystal.Web/Rendering/Style/StyleBoxData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFilterData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFlexibleBoxData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFontData.hpp"
#include "Krystal.Web/Rendering/Style/StyleGridData.hpp"
#include "Krystal.Web/Rendering/Style/StyleGridItemData.hpp"
#include "Krystal.Web/Rendering/Style/StyleInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMaskBorderData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMiscNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMultiColData.hpp"
#include "Krystal.Web/Rendering/Style/StyleNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleRareInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleRareNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleSurroundData.hpp"
#include "Krystal.Web/Rendering/Style/StyleTransformData.hpp"

namespace krys::web::style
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

  constexpr inline css::computed::Display ComputedStyleBase::OriginalDisplay() const noexcept
  {
    return static_cast<css::computed::Display>(_nonInheritedFlags.OriginalDisplay);
  }

  inline css::computed::Display ComputedStyleBase::EffectiveDisplay() const noexcept
  {
    return static_cast<css::computed::Display>(_nonInheritedFlags.EffectiveDisplay);
  }

  inline css::computed::Appearance ComputedStyleBase::UsedAppearance() const noexcept
  {
    return static_cast<css::computed::Appearance>(_nonInheritedData->MiscData->UsedAppearance);
  }

  inline css::computed::ContentVisibility ComputedStyleBase::UsedContentVisibility() const noexcept
  {
    return static_cast<css::computed::ContentVisibility>(_rareInheritedData->UsedContentVisibility);
  }

  inline css::computed::TouchAction ComputedStyleBase::UsedTouchAction() const noexcept
  {
    return _rareInheritedData->UsedTouchAction;
  }

  inline css::computed::ZIndex ComputedStyleBase::UsedZIndex() const noexcept
  {
    return _nonInheritedData->BoxData->UsedZIndex();
  }

  inline Maybe<PseudoElementType> ComputedStyleBase::GetPseudoElementType() const noexcept
  {
    return _nonInheritedFlags.PseudoElementType
             ? Maybe(static_cast<web::PseudoElementType>(_nonInheritedFlags.PseudoElementType - 1))
             : null;
  }

  inline const CSSOMStringAtom &ComputedStyleBase::PseudoElementNameArgument() const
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

  inline const CustomPropertyData &ComputedStyleBase::InheritedCustomProperties() const
  {
    return *_rareInheritedData->CustomProperties;
  }

  inline const CustomPropertyData &ComputedStyleBase::NonInheritedCustomProperties() const
  {
    return *_nonInheritedData->RareData->CustomProperties;
  }

  // MARK: - Zoom

  inline bool ComputedStyleBase::EvaluationTimeZoomEnabled() const noexcept
  {
    return _rareInheritedData->EvaluationTimeZoomEnabled;
  }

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
    if (UseSVGZoomRulesForLength())
    {
      return ZoomFactor(1.0f, DeviceScaleFactor());
    }

    if (EvaluationTimeZoomEnabled())
    {
      return ZoomFactor(UsedZoom(), DeviceScaleFactor());
    }

    return ZoomFactor(1.0f, DeviceScaleFactor());
  }

  // MARK: - Fonts

  inline const FontCascade &ComputedStyleBase::GetFontCascade() const
  {
    return _inheritedData->FontData->FontCascade;
  }

  inline css::computed::ContentLanguage ComputedStyleBase::ComputedLocale() const noexcept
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

  inline const css::computed::InsetBox &ComputedStyleBase::GetInsetBox() const
  {
    return _nonInheritedData->SurroundData->Inset;
  }

  inline const css::computed::MarginBox &ComputedStyleBase::GetMarginBox() const
  {
    return _nonInheritedData->SurroundData->Margin;
  }

  inline const css::computed::PaddingBox &ComputedStyleBase::GetPaddingBox() const
  {
    return _nonInheritedData->SurroundData->Padding;
  }

  inline const css::computed::ScrollMarginBox &ComputedStyleBase::GetScrollMarginBox() const
  {
    return _nonInheritedData->RareData->ScrollMargin;
  }

  inline const css::computed::ScrollPaddingBox &ComputedStyleBase::GetScrollPaddingBox() const
  {
    return _nonInheritedData->RareData->ScrollPadding;
  }

  inline const css::computed::ScrollTimelines &ComputedStyleBase::GetScrollTimelines() const
  {
    return _nonInheritedData->RareData->ScrollTimelines;
  }

  inline const css::computed::ViewTimelines &ComputedStyleBase::GetViewTimelines() const
  {
    return _nonInheritedData->RareData->ViewTimelines;
  }

  inline const css::computed::Animations &ComputedStyleBase::Animations() const
  {
    return _nonInheritedData->MiscData->Animations;
  }

  inline const css::computed::Transitions &ComputedStyleBase::Transitions() const
  {
    return _nonInheritedData->MiscData->Transitions;
  }

  inline const css::computed::BackgroundLayers &ComputedStyleBase::BackgroundLayers() const
  {
    return _nonInheritedData->BackgroundData->Background;
  }

  inline const css::computed::MaskLayers &ComputedStyleBase::MaskLayers() const
  {
    return _nonInheritedData->MiscData->Mask;
  }

  inline const css::computed::MaskBorder &ComputedStyleBase::MaskBorder() const
  {
    return _nonInheritedData->RareData->MaskBorder->MaskBorder;
  }

  inline const css::computed::BorderImage &ComputedStyleBase::BorderImage() const
  {
    return _nonInheritedData->SurroundData->Border.BorderImage->BorderImage;
  }

  inline const css::computed::TransformOrigin &ComputedStyleBase::TransformOrigin() const
  {
    return _nonInheritedData->MiscData->Transform->Origin;
  }

  inline const css::computed::PerspectiveOrigin &ComputedStyleBase::PerspectiveOrigin() const
  {
    return _nonInheritedData->RareData->PerspectiveOrigin;
  }

  inline const OutlineValue &ComputedStyleBase::Outline() const
  {
    return _nonInheritedData->BackgroundData->Outline;
  }

  inline const BorderData &ComputedStyleBase::Border() const
  {
    return _nonInheritedData->SurroundData->Border;
  }

  inline css::computed::LineWidthBox ComputedStyleBase::BorderWidth() const noexcept
  {
    return Border().BorderWidth();
  }

  inline const css::computed::BorderRadius &ComputedStyleBase::BorderRadii() const
  {
    return Border().Radii;
  }

  inline const BorderValue &ComputedStyleBase::BorderBottom() const
  {
    return Border().Bottom();
  }

  inline const BorderValue &ComputedStyleBase::BorderLeft() const
  {
    return Border().Left();
  }

  inline const BorderValue &ComputedStyleBase::BorderRight() const
  {
    return Border().Right();
  }

  inline const BorderValue &ComputedStyleBase::BorderTop() const
  {
    return Border().Top();
  }

  inline const BorderValue &ComputedStyleBase::ColumnRule() const
  {
    return _nonInheritedData->MiscData->MultiCol->ColumnRule;
  }

  // MARK: - Properties/descriptors that are not yet generated

  inline css::computed::CursorType ComputedStyleBase::GetCursorType() const noexcept
  {
    return static_cast<css::computed::CursorType>(_inheritedFlags.CursorType);
  }

  // FIXME: Support descriptors

  // FIXME: Add a type that encapsulates both caretColor() and hasAutoCaretColor().

  inline const css::computed::Color &ComputedStyleBase::CaretColor() const
  {
    return _rareInheritedData->CaretColor;
  }

  inline bool ComputedStyleBase::HasAutoCaretColor() const noexcept
  {
    return _rareInheritedData->HasAutoCaretColor;
  }
}
