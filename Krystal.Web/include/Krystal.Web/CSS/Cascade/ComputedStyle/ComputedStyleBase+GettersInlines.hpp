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

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase.hpp"

#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImage.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/NonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareNonInheritedData.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontData.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontPalette.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontStyle.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantAlternates.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantEastAsian.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantLigatures.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariantNumeric.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontVariationSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWeight.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontWidth.hpp"
#include "Krystal.Web/CSS/Grid/GridTrackSizingDirection.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"

namespace krys::web::css
{
  inline const computed::NonInheritedData &ComputedStyleBase::NonInheritedData() const noexcept
  {
    return *_nonInheritedData;
  }

  inline const computed::RareInheritedData &ComputedStyleBase::RareInheritedData() const noexcept
  {
    return *_rareInheritedData;
  }

  inline const computed::InheritedData &ComputedStyleBase::InheritedData() const noexcept
  {
    return *_inheritedData;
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

  inline bool ComputedStyleBase::UsesTreeCountingFunctions() const noexcept
  {
    return _nonInheritedFlags.UsesTreeCountingFunctions;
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

  inline bool ComputedStyleBase::DisallowsInheritanceFastPath() const noexcept
  {
    return _nonInheritedFlags.DisallowsInheritanceFastPath;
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
    return _nonInheritedData->RareData->HasDisplayAffectedByAnimations;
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

  inline bool ComputedStyleBase::HasAttrContent() const noexcept
  {
    return _nonInheritedData->RareData->HasAttrContent;
  }

  inline Maybe<size_t> ComputedStyleBase::UsedPositionOptionIndex() const noexcept
  {
    return UsedAnchorPositionNonInheritedData().PositionOptionIndex;
  }

  constexpr inline computed::Display ComputedStyleBase::OriginalDisplay() const noexcept
  {
    return DisplayNonInheritedData().OriginalDisplay;
  }

  inline computed::Display ComputedStyleBase::EffectiveDisplay() const noexcept
  {
    return DisplayNonInheritedData().EffectiveDisplay;
  }

  inline computed::Appearance ComputedStyleBase::UsedAppearance() const noexcept
  {
    return UsedUINonInheritedData().Appearance;
  }

  inline computed::ContentVisibility ComputedStyleBase::UsedContentVisibility() const noexcept
  {
    return UsedContainInheritedData().ContentVisibility;
  }

  inline computed::TouchAction ComputedStyleBase::UsedTouchAction() const noexcept
  {
    return UsedPointerEventsInheritedData().TouchAction;
  }

  inline computed::ZIndex ComputedStyleBase::UsedZIndex() const noexcept
  {
    return UsedCSS2NonInheritedData().ZIndex;
  }

  inline Maybe<css::PseudoElementType> ComputedStyleBase::GetPseudoElementType() const noexcept
  {
    return _nonInheritedFlags.PseudoElementType
             ? Maybe(static_cast<css::PseudoElementType>(_nonInheritedFlags.PseudoElementType - 1))
             : null;
  }

  inline const CSSOMStringAtom &ComputedStyleBase::PseudoElementNameArgument() const noexcept
  {
    return _nonInheritedData->RareData->PseudoElementNameArgument;
  }

  inline bool ComputedStyleBase::HasPseudoStyle(css::PseudoElementType pseudo) const noexcept
  {
    krys_debug_assert(css::AllPublicPseudoElementTypes.contains(pseudo));
    return EnumSet<css::PseudoElementType>::FromRaw(_nonInheritedFlags.PseudoBits).contains(pseudo);
  }

  inline bool ComputedStyleBase::HasAnyPublicPseudoStyles() const noexcept
  {
    return _nonInheritedFlags.PseudoBits != 0;
  }

  // MARK: - Custom properties

  inline const computed::CustomPropertyMap &ComputedStyleBase::InheritedCustomProperties() const noexcept
  {
    return _rareInheritedData->CustomProperties;
  }

  inline const computed::CustomPropertyMap &ComputedStyleBase::NonInheritedCustomProperties() const noexcept
  {
    return _nonInheritedData->RareData->CustomProperties;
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
    return UsedViewportInheritedData().Zoom;
  }

  inline ZoomFactor ComputedStyleBase::UsedZoomForLength() const noexcept
  {
    return ZoomFactor(UseSVGZoomRulesForLength() ? 1.0f : UsedZoom(), DeviceScaleFactor());
  }

  // MARK: - Fonts

  inline WritingMode ComputedStyleBase::GetWritingMode() const noexcept
  {
    return WritingModesInheritedData().WritingMode;
  }

  inline const FontCascade &ComputedStyleBase::GetFontCascade() const noexcept
  {
    return FontsInheritedData().FontData->FontCascade;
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
    return PositionNonInheritedData().Inset;
  }

  inline const computed::MarginBox &ComputedStyleBase::GetMarginBox() const noexcept
  {
    return BoxNonInheritedData().Margin;
  }

  inline const computed::PaddingBox &ComputedStyleBase::GetPaddingBox() const noexcept
  {
    return BoxNonInheritedData().Padding;
  }

  inline const computed::ScrollMarginBox &ComputedStyleBase::GetScrollMarginBox() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin;
  }

  inline const computed::ScrollPaddingBox &ComputedStyleBase::GetScrollPaddingBox() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding;
  }

  inline const computed::ScrollTimelines &ComputedStyleBase::GetScrollTimelines() const noexcept
  {
    return UsedScrollAnimationsNonInheritedData().ScrollTimelines;
  }

  inline const computed::ViewTimelines &ComputedStyleBase::GetViewTimelines() const noexcept
  {
    return UsedScrollAnimationsNonInheritedData().ViewTimelines;
  }

  inline const computed::Animations &ComputedStyleBase::Animations() const noexcept
  {
    return AnimationsNonInheritedData().Animations;
  }

  inline const computed::Transitions &ComputedStyleBase::Transitions() const noexcept
  {
    return TransitionsNonInheritedData().Transitions;
  }

  inline const computed::BackgroundLayers &ComputedStyleBase::BackgroundLayers() const noexcept
  {
    return BackgroundsNonInheritedData().BackgroundLayers;
  }

  inline const computed::MaskLayers &ComputedStyleBase::MaskLayers() const noexcept
  {
    return MaskingNonInheritedData().MaskLayers;
  }

  inline const computed::MaskBorder &ComputedStyleBase::MaskBorder() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder;
  }

  inline const computed::BorderImage &ComputedStyleBase::BorderImage() const noexcept
  {
    return BordersNonInheritedData().BorderImage;
  }

  inline computed::LineWidthBox ComputedStyleBase::BorderWidth() const noexcept
  {
    return {BorderTop().ComputedWidth(), BorderRight().ComputedWidth(), BorderBottom().ComputedWidth(),
            BorderLeft().ComputedWidth()};
  }

  inline const computed::BorderRadius &ComputedStyleBase::BorderRadii() const noexcept
  {
    return BordersNonInheritedData().BorderRadii;
  }

  inline bool ComputedStyleBase::BorderEqual(const ComputedStyleBase &other) const noexcept
  {
    const auto &a = BordersNonInheritedData();
    const auto &b = other.BordersNonInheritedData();
    return a.BorderTop == b.BorderTop && a.BorderRight == b.BorderRight && a.BorderBottom == b.BorderBottom
           && a.BorderLeft == b.BorderLeft && a.BorderRadii == b.BorderRadii
           && a.CornerShapes == b.CornerShapes && a.BorderImage == b.BorderImage;
  }

  inline const computed::BorderSide &ComputedStyleBase::BorderBottom() const noexcept
  {
    return BordersNonInheritedData().BorderBottom;
  }

  inline const computed::BorderSide &ComputedStyleBase::BorderLeft() const noexcept
  {
    return BordersNonInheritedData().BorderLeft;
  }

  inline const computed::BorderSide &ComputedStyleBase::BorderRight() const noexcept
  {
    return BordersNonInheritedData().BorderRight;
  }

  inline const computed::BorderSide &ComputedStyleBase::BorderTop() const noexcept
  {
    return BordersNonInheritedData().BorderTop;
  }

  // MARK: - Other property accessors

  inline computed::CursorType ComputedStyleBase::GetCursorType() const noexcept
  {
    return UIInheritedData().Cursor.Predefined;
  }

  // FIXME: Support descriptors

  // MARK: - Module data

  inline const computed::AlignNonInheritedData &ComputedStyleBase::AlignNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Align;
  }

  inline const computed::AnchorPositionNonInheritedData &
    ComputedStyleBase::AnchorPositionNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->AnchorPosition;
  }

  inline const computed::AnimationsNonInheritedData &
    ComputedStyleBase::AnimationsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Animations;
  }

  inline const computed::BackgroundsNonInheritedData &
    ComputedStyleBase::BackgroundsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Backgrounds;
  }

  inline const computed::BordersNonInheritedData &ComputedStyleBase::BordersNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Borders;
  }

  inline const computed::BoxNonInheritedData &ComputedStyleBase::BoxNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Box;
  }

  inline const computed::BreakInheritedData &ComputedStyleBase::BreakInheritedData() const noexcept
  {
    return _rareInheritedData->Break;
  }

  inline const computed::BreakNonInheritedData &ComputedStyleBase::BreakNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Break;
  }

  inline const computed::ColorAdjustInheritedData &
    ComputedStyleBase::ColorAdjustInheritedData() const noexcept
  {
    return _rareInheritedData->ColorAdjust;
  }

  inline const computed::ColorHDRInheritedData &ComputedStyleBase::ColorHDRInheritedData() const noexcept
  {
    return _rareInheritedData->ColorHDR;
  }

  inline const computed::ColorNonInheritedData &ComputedStyleBase::ColorNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Color;
  }

  inline const computed::CompositingNonInheritedData &
    ComputedStyleBase::CompositingNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Compositing;
  }

  inline const computed::ContainNonInheritedData &ComputedStyleBase::ContainNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Contain;
  }

  inline const computed::ContentInheritedData &ComputedStyleBase::ContentInheritedData() const noexcept
  {
    return _rareInheritedData->Content;
  }

  inline const computed::ContentNonInheritedData &ComputedStyleBase::ContentNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Content;
  }

  inline const computed::CSS2NonInheritedData &ComputedStyleBase::CSS2NonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->CSS2;
  }

  inline const computed::DisplayNonInheritedData &ComputedStyleBase::DisplayNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Display;
  }

  inline const computed::FillStrokeInheritedData &ComputedStyleBase::FillStrokeInheritedData() const noexcept
  {
    return _rareInheritedData->FillStroke;
  }

  inline const computed::FilterEffectsInheritedData &
    ComputedStyleBase::FilterEffectsInheritedData() const noexcept
  {
    return _rareInheritedData->FilterEffects;
  }

  inline const computed::FilterEffectsNonInheritedData &
    ComputedStyleBase::FilterEffectsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->FilterEffects;
  }

  inline const computed::FlexboxNonInheritedData &ComputedStyleBase::FlexboxNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Flexbox;
  }

  inline const computed::FontsInheritedData &ComputedStyleBase::FontsInheritedData() const noexcept
  {
    return _rareInheritedData->Fonts;
  }

  inline const computed::FormsNonInheritedData &ComputedStyleBase::FormsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Forms;
  }

  inline const computed::GapsNonInheritedData &ComputedStyleBase::GapsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Gaps;
  }

  inline const computed::GridNonInheritedData &ComputedStyleBase::GridNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Grid;
  }

  inline const computed::ImagesInheritedData &ComputedStyleBase::ImagesInheritedData() const noexcept
  {
    return _rareInheritedData->Images;
  }

  inline const computed::ImagesNonInheritedData &ComputedStyleBase::ImagesNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Images;
  }

  inline const computed::InlineInheritedData &ComputedStyleBase::InlineInheritedData() const noexcept
  {
    return _rareInheritedData->Inline;
  }

  inline const computed::InlineNonInheritedData &ComputedStyleBase::InlineNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Inline;
  }

  inline const computed::ListsInheritedData &ComputedStyleBase::ListsInheritedData() const noexcept
  {
    return _rareInheritedData->Lists;
  }

  inline const computed::ListsNonInheritedData &ComputedStyleBase::ListsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Lists;
  }

  inline const computed::MaskingInheritedData &ComputedStyleBase::MaskingInheritedData() const noexcept
  {
    return _rareInheritedData->Masking;
  }

  inline const computed::MaskingNonInheritedData &ComputedStyleBase::MaskingNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Masking;
  }

  inline const computed::MathMLInheritedData &ComputedStyleBase::MathMLInheritedData() const noexcept
  {
    return _rareInheritedData->MathML;
  }

  inline const computed::MotionNonInheritedData &ComputedStyleBase::MotionNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Motion;
  }

  inline const computed::MulticolNonInheritedData &
    ComputedStyleBase::MulticolNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Multicol;
  }

  inline const computed::OverflowInheritedData &ComputedStyleBase::OverflowInheritedData() const noexcept
  {
    return _rareInheritedData->Overflow;
  }

  inline const computed::OverflowNonInheritedData &
    ComputedStyleBase::OverflowNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Overflow;
  }

  inline const computed::OverscrollNonInheritedData &
    ComputedStyleBase::OverscrollNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Overscroll;
  }

  inline const computed::PointerEventsNonInheritedData &
    ComputedStyleBase::PointerEventsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->PointerEvents;
  }

  inline const computed::PositionNonInheritedData &
    ComputedStyleBase::PositionNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Position;
  }

  inline const computed::RhythmNonInheritedData &ComputedStyleBase::RhythmNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Rhythm;
  }

  inline const computed::RubyInheritedData &ComputedStyleBase::RubyInheritedData() const noexcept
  {
    return _rareInheritedData->Ruby;
  }

  inline const computed::ScrollAnchoringNonInheritedData &
    ComputedStyleBase::ScrollAnchoringNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->ScrollAnchoring;
  }

  inline const computed::ScrollAnimationsNonInheritedData &
    ComputedStyleBase::ScrollAnimationsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->ScrollAnimations;
  }

  inline const computed::ScrollbarsInheritedData &ComputedStyleBase::ScrollbarsInheritedData() const noexcept
  {
    return _rareInheritedData->Scrollbars;
  }

  inline const computed::ScrollbarsNonInheritedData &
    ComputedStyleBase::ScrollbarsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Scrollbars;
  }

  inline const computed::ScrollSnapNonInheritedData &
    ComputedStyleBase::ScrollSnapNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->ScrollSnap;
  }

  inline const computed::ShapesNonInheritedData &ComputedStyleBase::ShapesNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Shapes;
  }

  inline const computed::SizingNonInheritedData &ComputedStyleBase::SizingNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Sizing;
  }

  inline const computed::SpeechInheritedData &ComputedStyleBase::SpeechInheritedData() const noexcept
  {
    return _rareInheritedData->Speech;
  }

  inline const computed::SVGInheritedData &ComputedStyleBase::SVGInheritedData() const noexcept
  {
    return _rareInheritedData->SVG;
  }

  inline const computed::SVGNonInheritedData &ComputedStyleBase::SVGNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->SVG;
  }

  inline const computed::TablesInheritedData &ComputedStyleBase::TablesInheritedData() const noexcept
  {
    return _rareInheritedData->Tables;
  }

  inline const computed::TablesNonInheritedData &ComputedStyleBase::TablesNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Tables;
  }

  inline const computed::TextDecorationInheritedData &
    ComputedStyleBase::TextDecorationInheritedData() const noexcept
  {
    return _rareInheritedData->TextDecoration;
  }

  inline const computed::TextDecorationNonInheritedData &
    ComputedStyleBase::TextDecorationNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->TextDecoration;
  }

  inline const computed::TextInheritedData &ComputedStyleBase::TextInheritedData() const noexcept
  {
    return _rareInheritedData->Text;
  }

  inline const computed::TextNonInheritedData &ComputedStyleBase::TextNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Text;
  }

  inline const computed::TransformsNonInheritedData &
    ComputedStyleBase::TransformsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Transforms;
  }

  inline const computed::TransitionsNonInheritedData &
    ComputedStyleBase::TransitionsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Transitions;
  }

  inline const computed::UIInheritedData &ComputedStyleBase::UIInheritedData() const noexcept
  {
    return _rareInheritedData->UI;
  }

  inline const computed::UINonInheritedData &ComputedStyleBase::UINonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->UI;
  }

  inline const used::AnchorPositionNonInheritedData &
    ComputedStyleBase::UsedAnchorPositionNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->UsedAnchorPosition;
  }

  inline const used::ContainInheritedData &ComputedStyleBase::UsedContainInheritedData() const noexcept
  {
    return _rareInheritedData->UsedContain;
  }

  inline const used::CSS2NonInheritedData &ComputedStyleBase::UsedCSS2NonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->UsedCSS2;
  }

  inline const used::PointerEventsInheritedData &
    ComputedStyleBase::UsedPointerEventsInheritedData() const noexcept
  {
    return _rareInheritedData->UsedPointerEvents;
  }

  inline const used::ScrollAnimationsNonInheritedData &
    ComputedStyleBase::UsedScrollAnimationsNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->UsedScrollAnimations;
  }

  inline const used::TextDecorationInheritedData &
    ComputedStyleBase::UsedTextDecorationInheritedData() const noexcept
  {
    return _rareInheritedData->UsedTextDecoration;
  }

  inline const used::UINonInheritedData &ComputedStyleBase::UsedUINonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->UsedUI;
  }

  inline const used::ViewportInheritedData &ComputedStyleBase::UsedViewportInheritedData() const noexcept
  {
    return _rareInheritedData->UsedViewport;
  }

  inline const computed::ViewportNonInheritedData &
    ComputedStyleBase::ViewportNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->Viewport;
  }

  inline const computed::WillChangeNonInheritedData &
    ComputedStyleBase::WillChangeNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->WillChange;
  }

  inline const computed::WritingModesInheritedData &
    ComputedStyleBase::WritingModesInheritedData() const noexcept
  {
    return _rareInheritedData->WritingModes;
  }

  inline const computed::WritingModesNonInheritedData &
    ComputedStyleBase::WritingModesNonInheritedData() const noexcept
  {
    return _nonInheritedData->RareData->WritingModes;
  }
}
