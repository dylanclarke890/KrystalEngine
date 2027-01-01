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

#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Animation/WebAnimationTypes.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImage.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/NonInheritedData.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontData.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFamily.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFeatureSettings.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontPalette.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontSize.hpp"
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
#include "Krystal.Web/CSS/UI/Computed/Appearance.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeDescription.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css
{
  KRYS_ALWAYS_INLINE const computed::NonInheritedData &ComputedStyle::NonInheritedData() const noexcept
  {
    return *_nonInheritedData;
  }

  KRYS_ALWAYS_INLINE const computed::InheritedData &ComputedStyle::InheritedData() const noexcept
  {
    return *_inheritedData;
  }

  // MARK: - Non-property getters

  inline bool ComputedStyle::UsesViewportUnits() const noexcept
  {
    return _nonInheritedFlags.UsesViewportUnits;
  }

  inline bool ComputedStyle::UsesContainerUnits() const noexcept
  {
    return _nonInheritedFlags.UsesContainerUnits;
  }

  inline bool ComputedStyle::UsesTreeCountingFunctions() const noexcept
  {
    return _nonInheritedFlags.UsesTreeCountingFunctions;
  }

  inline bool ComputedStyle::IsLink() const noexcept
  {
    return _nonInheritedFlags.IsLink;
  }

  inline bool ComputedStyle::EmptyState() const noexcept
  {
    return _nonInheritedFlags.EmptyState;
  }

  inline bool ComputedStyle::FirstChildState() const noexcept
  {
    return _nonInheritedFlags.FirstChildState;
  }

  inline bool ComputedStyle::LastChildState() const noexcept
  {
    return _nonInheritedFlags.LastChildState;
  }

  inline bool ComputedStyle::HasExplicitlyInheritedProperties() const noexcept
  {
    return _nonInheritedFlags.HasExplicitlyInheritedProperties;
  }

  inline bool ComputedStyle::DisallowsInheritanceFastPath() const noexcept
  {
    return _nonInheritedFlags.DisallowsInheritanceFastPath;
  }

  inline bool ComputedStyle::EffectiveInert() const noexcept
  {
    return _inheritedData->EffectiveInert;
  }

  inline web::LineBoxSizing ComputedStyle::LineBoxSizing() const noexcept
  {
    return static_cast<web::LineBoxSizing>(_inheritedData->LineBoxSizing);
  }

  inline bool ComputedStyle::IsInSubtreeWithBlendMode() const noexcept
  {
    return _inheritedData->IsInSubtreeWithBlendMode;
  }

  inline bool ComputedStyle::IsForceHidden() const noexcept
  {
    return _inheritedData->IsForceHidden;
  }

  inline bool ComputedStyle::HasDisplayAffectedByAnimations() const noexcept
  {
    return _nonInheritedData->HasDisplayAffectedByAnimations;
  }

  inline bool ComputedStyle::UsesAnchorFunctions() const noexcept
  {
    return _nonInheritedData->UsesAnchorFunctions;
  }

  inline EnumSet<BoxAxis> ComputedStyle::AnchorFunctionScrollCompensatedAxes() const noexcept
  {
    return EnumSet<BoxAxis>::FromRaw(_nonInheritedData->AnchorFunctionScrollCompensatedAxes);
  }

  inline bool ComputedStyle::IsPopoverInvoker() const noexcept
  {
    return _nonInheritedData->IsPopoverInvoker;
  }

  inline bool ComputedStyle::AutoRevealsWhenFound() const noexcept
  {
    return _inheritedData->AutoRevealsWhenFound;
  }

  inline bool ComputedStyle::NativeAppearanceDisabled() const noexcept
  {
    return _nonInheritedData->NativeAppearanceDisabled;
  }

  inline bool ComputedStyle::HasAttrContent() const noexcept
  {
    return _nonInheritedData->HasAttrContent;
  }

  inline Maybe<size_t> ComputedStyle::UsedPositionOptionIndex() const noexcept
  {
    return UsedAnchorPositionNonInheritedData().PositionOptionIndex;
  }

  constexpr inline computed::Display ComputedStyle::OriginalDisplay() const noexcept
  {
    return DisplayNonInheritedData().OriginalDisplay;
  }

  inline computed::Display ComputedStyle::EffectiveDisplay() const noexcept
  {
    return DisplayNonInheritedData().EffectiveDisplay;
  }

  inline computed::Appearance ComputedStyle::UsedAppearance() const noexcept
  {
    return UsedUINonInheritedData().Appearance;
  }

  inline computed::ContentVisibility ComputedStyle::UsedContentVisibility() const noexcept
  {
    return UsedContainInheritedData().ContentVisibility;
  }

  inline computed::TouchAction ComputedStyle::UsedTouchAction() const noexcept
  {
    return UsedPointerEventsInheritedData().TouchAction;
  }

  inline computed::Float ComputedStyle::UsedFloat() const noexcept
  {
    return UsedCSS2NonInheritedData().IgnoresFloat ? computed::Float::None : CSS2NonInheritedData().Floating;
  }

  inline computed::ZIndex ComputedStyle::UsedZIndex() const noexcept
  {
    return UsedCSS2NonInheritedData().ZIndex;
  }

  inline Maybe<css::PseudoElementType> ComputedStyle::GetPseudoElementType() const noexcept
  {
    return _nonInheritedFlags.PseudoElementType
             ? Maybe(static_cast<css::PseudoElementType>(_nonInheritedFlags.PseudoElementType - 1))
             : null;
  }

  inline const CSSOMStringAtom &ComputedStyle::PseudoElementNameArgument() const noexcept
  {
    return _nonInheritedData->PseudoElementNameArgument;
  }

  inline bool ComputedStyle::HasPseudoStyle(css::PseudoElementType pseudo) const noexcept
  {
    krys_debug_assert(css::AllPublicPseudoElementTypes.contains(pseudo));
    return EnumSet<css::PseudoElementType>::FromRaw(_nonInheritedFlags.PseudoBits).contains(pseudo);
  }

  // MARK: - Custom properties

  inline const computed::CustomPropertyMap &ComputedStyle::InheritedCustomProperties() const noexcept
  {
    return _inheritedData->CustomProperties;
  }

  inline const computed::CustomPropertyMap &ComputedStyle::NonInheritedCustomProperties() const noexcept
  {
    return _nonInheritedData->CustomProperties;
  }

  // MARK: - Zoom

  inline float ComputedStyle::DeviceScaleFactor() const noexcept
  {
    return _inheritedData->DeviceScaleFactor;
  }

  inline bool ComputedStyle::UseSVGZoomRulesForLength() const noexcept
  {
    return _nonInheritedData->UseSVGZoomRulesForLength;
  }

  inline float ComputedStyle::UsedZoom() const noexcept
  {
    return UsedViewportInheritedData().Zoom;
  }

  inline ZoomFactor ComputedStyle::UsedZoomForLength() const noexcept
  {
    return ZoomFactor(UseSVGZoomRulesForLength() ? 1.0f : UsedZoom(), DeviceScaleFactor());
  }

  // MARK: - Fonts

  inline WritingMode ComputedStyle::GetWritingMode() const noexcept
  {
    return WritingModesInheritedData().WritingMode;
  }

  inline const FontCascade &ComputedStyle::GetFontCascade() const noexcept
  {
    return FontsInheritedData().FontData->FontCascade;
  }

  inline computed::ContentLanguage ComputedStyle::ComputedLocale() const noexcept
  {
    return GetFontDescription().Locale.Computed();
  }

  inline float ComputedStyle::UsedLetterSpacing() const noexcept
  {
    return GetFontCascade().LetterSpacing();
  }

  inline float ComputedStyle::UsedWordSpacing() const noexcept
  {
    return GetFontCascade().WordSpacing();
  }

  // MARK: - Aggregates

  // MARK: - Other property accessors

  // FIXME: Support descriptors

  // MARK: - Module data

  inline const computed::AlignNonInheritedData &ComputedStyle::AlignNonInheritedData() const noexcept
  {
    return _nonInheritedData->Align;
  }

  inline const computed::AnchorPositionNonInheritedData &
    ComputedStyle::AnchorPositionNonInheritedData() const noexcept
  {
    return *_nonInheritedData->AnchorPosition;
  }

  inline const computed::AnimationsNonInheritedData &
    ComputedStyle::AnimationsNonInheritedData() const noexcept
  {
    return _nonInheritedData->Animations;
  }

  inline const computed::BackgroundsNonInheritedData &
    ComputedStyle::BackgroundsNonInheritedData() const noexcept
  {
    return _nonInheritedData->Backgrounds;
  }

  inline const computed::BordersNonInheritedData &ComputedStyle::BordersNonInheritedData() const noexcept
  {
    return *_nonInheritedData->Borders;
  }

  inline const computed::BoxNonInheritedData &ComputedStyle::BoxNonInheritedData() const noexcept
  {
    return _nonInheritedData->Box;
  }

  inline const computed::BreakInheritedData &ComputedStyle::BreakInheritedData() const noexcept
  {
    return _inheritedData->Break;
  }

  inline const computed::BreakNonInheritedData &ComputedStyle::BreakNonInheritedData() const noexcept
  {
    return _nonInheritedData->Break;
  }

  inline const computed::ColorAdjustInheritedData &ComputedStyle::ColorAdjustInheritedData() const noexcept
  {
    return _inheritedData->ColorAdjust;
  }

  inline const computed::ColorHDRInheritedData &ComputedStyle::ColorHDRInheritedData() const noexcept
  {
    return _inheritedData->ColorHDR;
  }

  inline const computed::ColorNonInheritedData &ComputedStyle::ColorNonInheritedData() const noexcept
  {
    return _nonInheritedData->Color;
  }

  inline const computed::CompositingNonInheritedData &
    ComputedStyle::CompositingNonInheritedData() const noexcept
  {
    return _nonInheritedData->Compositing;
  }

  inline const computed::ContainNonInheritedData &ComputedStyle::ContainNonInheritedData() const noexcept
  {
    return _nonInheritedData->Contain;
  }

  inline const computed::ContentInheritedData &ComputedStyle::ContentInheritedData() const noexcept
  {
    return _inheritedData->Content;
  }

  inline const computed::ContentNonInheritedData &ComputedStyle::ContentNonInheritedData() const noexcept
  {
    return _nonInheritedData->Content;
  }

  inline const computed::CSS2NonInheritedData &ComputedStyle::CSS2NonInheritedData() const noexcept
  {
    return _nonInheritedData->CSS2;
  }

  inline const computed::DisplayNonInheritedData &ComputedStyle::DisplayNonInheritedData() const noexcept
  {
    return _nonInheritedData->Display;
  }

  inline const computed::FillStrokeInheritedData &ComputedStyle::FillStrokeInheritedData() const noexcept
  {
    return *_inheritedData->FillStroke;
  }

  inline const computed::FilterEffectsInheritedData &
    ComputedStyle::FilterEffectsInheritedData() const noexcept
  {
    return _inheritedData->FilterEffects;
  }

  inline const computed::FilterEffectsNonInheritedData &
    ComputedStyle::FilterEffectsNonInheritedData() const noexcept
  {
    return _nonInheritedData->FilterEffects;
  }

  inline const computed::FlexboxNonInheritedData &ComputedStyle::FlexboxNonInheritedData() const noexcept
  {
    return _nonInheritedData->Flexbox;
  }

  inline const computed::FontsInheritedData &ComputedStyle::FontsInheritedData() const noexcept
  {
    return _inheritedData->Fonts;
  }

  inline const computed::FormsNonInheritedData &ComputedStyle::FormsNonInheritedData() const noexcept
  {
    return _nonInheritedData->Forms;
  }

  inline const computed::GapsNonInheritedData &ComputedStyle::GapsNonInheritedData() const noexcept
  {
    return _nonInheritedData->Gaps;
  }

  inline const computed::GridNonInheritedData &ComputedStyle::GridNonInheritedData() const noexcept
  {
    return *_nonInheritedData->Grid;
  }

  inline const computed::ImagesInheritedData &ComputedStyle::ImagesInheritedData() const noexcept
  {
    return _inheritedData->Images;
  }

  inline const computed::ImagesNonInheritedData &ComputedStyle::ImagesNonInheritedData() const noexcept
  {
    return _nonInheritedData->Images;
  }

  inline const computed::InlineInheritedData &ComputedStyle::InlineInheritedData() const noexcept
  {
    return _inheritedData->Inline;
  }

  inline const computed::InlineNonInheritedData &ComputedStyle::InlineNonInheritedData() const noexcept
  {
    return _nonInheritedData->Inline;
  }

  inline const computed::ListsInheritedData &ComputedStyle::ListsInheritedData() const noexcept
  {
    return _inheritedData->Lists;
  }

  inline const computed::ListsNonInheritedData &ComputedStyle::ListsNonInheritedData() const noexcept
  {
    return _nonInheritedData->Lists;
  }

  inline const computed::MaskingInheritedData &ComputedStyle::MaskingInheritedData() const noexcept
  {
    return _inheritedData->Masking;
  }

  inline const computed::MaskingNonInheritedData &ComputedStyle::MaskingNonInheritedData() const noexcept
  {
    return *_nonInheritedData->Masking;
  }

  inline const computed::MathMLInheritedData &ComputedStyle::MathMLInheritedData() const noexcept
  {
    return _inheritedData->MathML;
  }

  inline const computed::MotionNonInheritedData &ComputedStyle::MotionNonInheritedData() const noexcept
  {
    return _nonInheritedData->Motion;
  }

  inline const computed::MulticolNonInheritedData &ComputedStyle::MulticolNonInheritedData() const noexcept
  {
    return _nonInheritedData->Multicol;
  }

  inline const computed::OverflowInheritedData &ComputedStyle::OverflowInheritedData() const noexcept
  {
    return _inheritedData->Overflow;
  }

  inline const computed::OverflowNonInheritedData &ComputedStyle::OverflowNonInheritedData() const noexcept
  {
    return _nonInheritedData->Overflow;
  }

  inline const computed::OverscrollNonInheritedData &
    ComputedStyle::OverscrollNonInheritedData() const noexcept
  {
    return _nonInheritedData->Overscroll;
  }

  inline const computed::PointerEventsNonInheritedData &
    ComputedStyle::PointerEventsNonInheritedData() const noexcept
  {
    return _nonInheritedData->PointerEvents;
  }

  inline const computed::PositionNonInheritedData &ComputedStyle::PositionNonInheritedData() const noexcept
  {
    return _nonInheritedData->Position;
  }

  inline const computed::RhythmNonInheritedData &ComputedStyle::RhythmNonInheritedData() const noexcept
  {
    return _nonInheritedData->Rhythm;
  }

  inline const computed::RubyInheritedData &ComputedStyle::RubyInheritedData() const noexcept
  {
    return _inheritedData->Ruby;
  }

  inline const computed::ScrollAnchoringNonInheritedData &
    ComputedStyle::ScrollAnchoringNonInheritedData() const noexcept
  {
    return _nonInheritedData->ScrollAnchoring;
  }

  inline const computed::ScrollAnimationsNonInheritedData &
    ComputedStyle::ScrollAnimationsNonInheritedData() const noexcept
  {
    return *_nonInheritedData->ScrollAnimations;
  }

  inline const computed::ScrollbarsInheritedData &ComputedStyle::ScrollbarsInheritedData() const noexcept
  {
    return _inheritedData->Scrollbars;
  }

  inline const computed::ScrollbarsNonInheritedData &
    ComputedStyle::ScrollbarsNonInheritedData() const noexcept
  {
    return _nonInheritedData->Scrollbars;
  }

  inline const computed::ScrollSnapNonInheritedData &
    ComputedStyle::ScrollSnapNonInheritedData() const noexcept
  {
    return _nonInheritedData->ScrollSnap;
  }

  inline const computed::ShapesNonInheritedData &ComputedStyle::ShapesNonInheritedData() const noexcept
  {
    return _nonInheritedData->Shapes;
  }

  inline const computed::SizingNonInheritedData &ComputedStyle::SizingNonInheritedData() const noexcept
  {
    return _nonInheritedData->Sizing;
  }

  inline const computed::SpeechInheritedData &ComputedStyle::SpeechInheritedData() const noexcept
  {
    return _inheritedData->Speech;
  }

  inline const computed::SVGInheritedData &ComputedStyle::SVGInheritedData() const noexcept
  {
    return *_inheritedData->SVG;
  }

  inline const computed::SVGNonInheritedData &ComputedStyle::SVGNonInheritedData() const noexcept
  {
    return *_nonInheritedData->SVG;
  }

  inline const computed::TablesInheritedData &ComputedStyle::TablesInheritedData() const noexcept
  {
    return _inheritedData->Tables;
  }

  inline const computed::TablesNonInheritedData &ComputedStyle::TablesNonInheritedData() const noexcept
  {
    return _nonInheritedData->Tables;
  }

  inline const computed::TextDecorationInheritedData &
    ComputedStyle::TextDecorationInheritedData() const noexcept
  {
    return _inheritedData->TextDecoration;
  }

  inline const computed::TextDecorationNonInheritedData &
    ComputedStyle::TextDecorationNonInheritedData() const noexcept
  {
    return _nonInheritedData->TextDecoration;
  }

  inline const computed::TextInheritedData &ComputedStyle::TextInheritedData() const noexcept
  {
    return _inheritedData->Text;
  }

  inline const computed::TextNonInheritedData &ComputedStyle::TextNonInheritedData() const noexcept
  {
    return _nonInheritedData->Text;
  }

  inline const computed::TransformsNonInheritedData &
    ComputedStyle::TransformsNonInheritedData() const noexcept
  {
    return *_nonInheritedData->Transforms;
  }

  inline const computed::TransitionsNonInheritedData &
    ComputedStyle::TransitionsNonInheritedData() const noexcept
  {
    return _nonInheritedData->Transitions;
  }

  inline const computed::UIInheritedData &ComputedStyle::UIInheritedData() const noexcept
  {
    return _inheritedData->UI;
  }

  inline const computed::UINonInheritedData &ComputedStyle::UINonInheritedData() const noexcept
  {
    return _nonInheritedData->UI;
  }

  inline const used::AnchorPositionNonInheritedData &
    ComputedStyle::UsedAnchorPositionNonInheritedData() const noexcept
  {
    return _nonInheritedData->UsedAnchorPosition;
  }

  inline const used::ContainInheritedData &ComputedStyle::UsedContainInheritedData() const noexcept
  {
    return _inheritedData->UsedContain;
  }

  inline const used::CSS2NonInheritedData &ComputedStyle::UsedCSS2NonInheritedData() const noexcept
  {
    return _nonInheritedData->UsedCSS2;
  }

  inline const used::PointerEventsInheritedData &
    ComputedStyle::UsedPointerEventsInheritedData() const noexcept
  {
    return _inheritedData->UsedPointerEvents;
  }

  inline const used::ScrollAnimationsNonInheritedData &
    ComputedStyle::UsedScrollAnimationsNonInheritedData() const noexcept
  {
    return _nonInheritedData->UsedScrollAnimations;
  }

  inline const used::TextDecorationInheritedData &
    ComputedStyle::UsedTextDecorationInheritedData() const noexcept
  {
    return _inheritedData->UsedTextDecoration;
  }

  inline const used::UINonInheritedData &ComputedStyle::UsedUINonInheritedData() const noexcept
  {
    return _nonInheritedData->UsedUI;
  }

  inline const used::ViewportInheritedData &ComputedStyle::UsedViewportInheritedData() const noexcept
  {
    return _inheritedData->UsedViewport;
  }

  inline const computed::ViewportNonInheritedData &ComputedStyle::ViewportNonInheritedData() const noexcept
  {
    return _nonInheritedData->Viewport;
  }

  inline const computed::WillChangeNonInheritedData &
    ComputedStyle::WillChangeNonInheritedData() const noexcept
  {
    return _nonInheritedData->WillChange;
  }

  inline const computed::WritingModesInheritedData &ComputedStyle::WritingModesInheritedData() const noexcept
  {
    return _inheritedData->WritingModes;
  }

  inline const computed::WritingModesNonInheritedData &
    ComputedStyle::WritingModesNonInheritedData() const noexcept
  {
    return _nonInheritedData->WritingModes;
  }

  // FIXME: These return a different value from the one their setters compare: rename them Used*() and add
  // getters for the stored values.

  // FIXME: Support font properties.

  inline const css::computed::SVGPathData &ComputedStyle::D() const noexcept
  {
    return SVGNonInheritedData().D;
  }

  inline const css::computed::SVGRadius &ComputedStyle::R() const noexcept
  {
    return SVGNonInheritedData().R;
  }

  inline const css::computed::SVGCoordinateComponent &ComputedStyle::X() const noexcept
  {
    return SVGNonInheritedData().X;
  }

  inline const css::computed::SVGCoordinateComponent &ComputedStyle::Y() const noexcept
  {
    return SVGNonInheritedData().Y;
  }

  // Each comparison is true without reading the values when the styles share the group they're in.

  inline bool ComputedStyle::ColumnSpanEqual(const ComputedStyle &other) const noexcept
  {
    const auto &data = _nonInheritedData;
    const auto &otherData = other._nonInheritedData;
    return data.get() == otherData.get() || data->Multicol.ColumnSpan == otherData->Multicol.ColumnSpan;
  }

  inline bool ComputedStyle::ContainerTypeAndNamesEqual(const ComputedStyle &other) const noexcept
  {
    return _nonInheritedData.get() == other._nonInheritedData.get()
           || (ContainerType() == other.ContainerType() && ContainerNames() == other.ContainerNames());
  }

  inline bool ComputedStyle::ScrollPaddingEqual(const ComputedStyle &other) const noexcept
  {
    const auto &data = _nonInheritedData;
    const auto &otherData = other._nonInheritedData;
    return data.get() == otherData.get()
           || data->ScrollSnap.ScrollPadding == otherData->ScrollSnap.ScrollPadding;
  }

  inline bool ComputedStyle::FontCascadeEqual(const ComputedStyle &other) const noexcept
  {
    const auto &fontData = FontsInheritedData().FontData;
    const auto &otherFontData = other.FontsInheritedData().FontData;
    return fontData.get() == otherFontData.get() || fontData->FontCascade == otherFontData->FontCascade;
  }

#pragma region Align

  inline css::computed::AlignContent ComputedStyle::AlignContent() const noexcept
  {
    return AlignNonInheritedData().AlignContent;
  }

  inline css::computed::AlignItems ComputedStyle::AlignItems() const noexcept
  {
    return AlignNonInheritedData().AlignItems;
  }

  inline css::computed::AlignSelf ComputedStyle::AlignSelf() const noexcept
  {
    return AlignNonInheritedData().AlignSelf;
  }

  inline css::computed::JustifyContent ComputedStyle::JustifyContent() const noexcept
  {
    return AlignNonInheritedData().JustifyContent;
  }

  inline css::computed::JustifyItems ComputedStyle::JustifyItems() const noexcept
  {
    return AlignNonInheritedData().JustifyItems;
  }

  inline css::computed::JustifySelf ComputedStyle::JustifySelf() const noexcept
  {
    return AlignNonInheritedData().JustifySelf;
  }

#pragma endregion

#pragma region AnchorPosition

  inline const css::computed::AnchorName &ComputedStyle::AnchorNames() const noexcept
  {
    return AnchorPositionNonInheritedData().AnchorNames;
  }

  inline const css::computed::NameScope &ComputedStyle::AnchorScope() const noexcept
  {
    return AnchorPositionNonInheritedData().AnchorScope;
  }

  inline const css::computed::PositionAnchor &ComputedStyle::PositionAnchor() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionAnchor;
  }

  inline css::computed::PositionArea ComputedStyle::PositionArea() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionArea;
  }

  inline const css::computed::PositionTryFallbacks &ComputedStyle::PositionTryFallbacks() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionTryFallbacks;
  }

  inline css::computed::PositionTryOrder ComputedStyle::PositionTryOrder() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionTryOrder;
  }

  inline css::computed::PositionVisibility ComputedStyle::PositionVisibility() const noexcept
  {
    return AnchorPositionNonInheritedData().PositionVisibility;
  }

#pragma endregion

#pragma region Animations

  inline const computed::Animations &ComputedStyle::Animations() const noexcept
  {
    return AnimationsNonInheritedData().Animations;
  }

#pragma endregion

#pragma region Backgrounds

  inline const css::computed::Color &ComputedStyle::BackgroundColor() const noexcept
  {
    return BackgroundsNonInheritedData().BackgroundColor;
  }

  inline const computed::BackgroundLayers &ComputedStyle::BackgroundLayers() const noexcept
  {
    return BackgroundsNonInheritedData().BackgroundLayers;
  }

#pragma endregion

#pragma region Borders

  inline const css::computed::BorderImageOutset &ComputedStyle::BorderImageOutset() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Outset;
  }

  inline const css::computed::BorderImageRepeat &ComputedStyle::BorderImageRepeat() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Repeat;
  }

  inline const css::computed::BorderImageSlice &ComputedStyle::BorderImageSlice() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Slice;
  }

  inline const css::computed::BorderImageSource &ComputedStyle::BorderImageSource() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Source;
  }

  inline const css::computed::BorderImageWidth &ComputedStyle::BorderImageWidth() const noexcept
  {
    return BordersNonInheritedData().BorderImage.Width;
  }

  inline const css::computed::BoxShadow &ComputedStyle::BoxShadow() const noexcept
  {
    return BordersNonInheritedData().BoxShadow;
  }

  inline const css::computed::Color &ComputedStyle::BorderBottomColor() const noexcept
  {
    return BordersNonInheritedData().BorderBottom.Color;
  }

  inline const css::computed::BorderRadiusValue &ComputedStyle::BorderBottomLeftRadius() const noexcept
  {
    return BordersNonInheritedData().BorderRadii.BottomLeft();
  }

  inline bool ComputedStyle::HasExplicitlySetBorderBottomLeftRadius() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetBorderBottomLeftRadius;
  }

  inline const css::computed::BorderRadiusValue &ComputedStyle::BorderBottomRightRadius() const noexcept
  {
    return BordersNonInheritedData().BorderRadii.BottomRight();
  }

  inline bool ComputedStyle::HasExplicitlySetBorderBottomRightRadius() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetBorderBottomRightRadius;
  }

  inline css::computed::BorderStyle ComputedStyle::BorderBottomStyle() const noexcept
  {
    return BordersNonInheritedData().BorderBottom.Style;
  }

  inline computed::LineWidth ComputedStyle::BorderBottomWidth() const noexcept
  {
    return BorderBottom().ComputedWidth();
  }

  inline const css::computed::Color &ComputedStyle::BorderLeftColor() const noexcept
  {
    return BordersNonInheritedData().BorderLeft.Color;
  }

  inline css::computed::BorderStyle ComputedStyle::BorderLeftStyle() const noexcept
  {
    return BordersNonInheritedData().BorderLeft.Style;
  }

  inline computed::LineWidth ComputedStyle::BorderLeftWidth() const noexcept
  {
    return BorderLeft().ComputedWidth();
  }

  inline const css::computed::Color &ComputedStyle::BorderRightColor() const noexcept
  {
    return BordersNonInheritedData().BorderRight.Color;
  }

  inline css::computed::BorderStyle ComputedStyle::BorderRightStyle() const noexcept
  {
    return BordersNonInheritedData().BorderRight.Style;
  }

  inline computed::LineWidth ComputedStyle::BorderRightWidth() const noexcept
  {
    return BorderRight().ComputedWidth();
  }

  inline const css::computed::Color &ComputedStyle::BorderTopColor() const noexcept
  {
    return BordersNonInheritedData().BorderTop.Color;
  }

  inline const css::computed::BorderRadiusValue &ComputedStyle::BorderTopLeftRadius() const noexcept
  {
    return BordersNonInheritedData().BorderRadii.TopLeft();
  }

  inline bool ComputedStyle::HasExplicitlySetBorderTopLeftRadius() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetBorderTopLeftRadius;
  }

  inline const css::computed::BorderRadiusValue &ComputedStyle::BorderTopRightRadius() const noexcept
  {
    return BordersNonInheritedData().BorderRadii.TopRight();
  }

  inline bool ComputedStyle::HasExplicitlySetBorderTopRightRadius() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetBorderTopRightRadius;
  }

  inline css::computed::BorderStyle ComputedStyle::BorderTopStyle() const noexcept
  {
    return BordersNonInheritedData().BorderTop.Style;
  }

  inline computed::LineWidth ComputedStyle::BorderTopWidth() const noexcept
  {
    return BorderTop().ComputedWidth();
  }

  inline const css::computed::CornerShapeValue &ComputedStyle::CornerBottomLeftShape() const noexcept
  {
    return BordersNonInheritedData().CornerShapes.BottomLeft();
  }

  inline const css::computed::CornerShapeValue &ComputedStyle::CornerBottomRightShape() const noexcept
  {
    return BordersNonInheritedData().CornerShapes.BottomRight();
  }

  inline const css::computed::CornerShapeValue &ComputedStyle::CornerTopLeftShape() const noexcept
  {
    return BordersNonInheritedData().CornerShapes.TopLeft();
  }

  inline const css::computed::CornerShapeValue &ComputedStyle::CornerTopRightShape() const noexcept
  {
    return BordersNonInheritedData().CornerShapes.TopRight();
  }

  inline css::computed::LineWidth ComputedStyle::BorderWidthStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? BorderLeftWidth() : BorderRightWidth();
    }
    return writingMode.IsInlineTopToBottom() ? BorderTopWidth() : BorderBottomWidth();
  }

  inline css::computed::LineWidth ComputedStyle::BorderWidthStart() const noexcept
  {
    return BorderWidthStart(GetWritingMode());
  }

  inline css::computed::LineWidth ComputedStyle::BorderWidthEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? BorderRightWidth() : BorderLeftWidth();
    }
    return writingMode.IsInlineTopToBottom() ? BorderBottomWidth() : BorderTopWidth();
  }

  inline css::computed::LineWidth ComputedStyle::BorderWidthEnd() const noexcept
  {
    return BorderWidthEnd(GetWritingMode());
  }

  inline css::computed::LineWidth ComputedStyle::BorderWidthBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return BorderLeftWidth();
      case FlowDirection::RightToLeft: return BorderRightWidth();
      case FlowDirection::TopToBottom: return BorderTopWidth();
      case FlowDirection::BottomToTop: return BorderBottomWidth();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return BorderBottomWidth();
  }

  inline css::computed::LineWidth ComputedStyle::BorderWidthBefore() const noexcept
  {
    return BorderWidthBefore(GetWritingMode());
  }

  inline css::computed::LineWidth ComputedStyle::BorderWidthAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return BorderRightWidth();
      case FlowDirection::RightToLeft: return BorderLeftWidth();
      case FlowDirection::TopToBottom: return BorderBottomWidth();
      case FlowDirection::BottomToTop: return BorderTopWidth();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return BorderTopWidth();
  }

  inline css::computed::LineWidth ComputedStyle::BorderWidthAfter() const noexcept
  {
    return BorderWidthAfter(GetWritingMode());
  }

  inline const computed::BorderSide &ComputedStyle::BorderBefore() const noexcept
  {
    return BorderBefore(GetWritingMode());
  }

  inline const computed::BorderSide &ComputedStyle::BorderAfter() const noexcept
  {
    return BorderAfter(GetWritingMode());
  }

  inline const computed::BorderSide &ComputedStyle::BorderStart() const noexcept
  {
    return BorderStart(GetWritingMode());
  }

  inline const computed::BorderSide &ComputedStyle::BorderEnd() const noexcept
  {
    return BorderEnd(GetWritingMode());
  }

  inline const computed::BorderSide &ComputedStyle::BorderTop() const noexcept
  {
    return BordersNonInheritedData().BorderTop;
  }

  inline const computed::BorderSide &ComputedStyle::BorderRight() const noexcept
  {
    return BordersNonInheritedData().BorderRight;
  }

  inline const computed::BorderSide &ComputedStyle::BorderBottom() const noexcept
  {
    return BordersNonInheritedData().BorderBottom;
  }

  inline const computed::BorderSide &ComputedStyle::BorderLeft() const noexcept
  {
    return BordersNonInheritedData().BorderLeft;
  }

  inline computed::LineWidthBox ComputedStyle::BorderWidth() const noexcept
  {
    return {BorderTop().ComputedWidth(), BorderRight().ComputedWidth(), BorderBottom().ComputedWidth(),
            BorderLeft().ComputedWidth()};
  }

  inline const computed::BorderRadius &ComputedStyle::BorderRadii() const noexcept
  {
    return BordersNonInheritedData().BorderRadii;
  }

  inline bool ComputedStyle::BorderEqual(const ComputedStyle &other) const noexcept
  {
    const auto &a = BordersNonInheritedData();
    const auto &b = other.BordersNonInheritedData();
    return a.BorderTop == b.BorderTop && a.BorderRight == b.BorderRight && a.BorderBottom == b.BorderBottom
           && a.BorderLeft == b.BorderLeft && a.BorderRadii == b.BorderRadii
           && a.CornerShapes == b.CornerShapes && a.BorderImage == b.BorderImage;
  }

  inline const computed::BorderImage &ComputedStyle::BorderImage() const noexcept
  {
    return BordersNonInheritedData().BorderImage;
  }

#pragma endregion

#pragma region Box

  inline css::computed::MarginTrim ComputedStyle::MarginTrim() const noexcept
  {
    return BoxNonInheritedData().MarginTrim;
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginBottom() const noexcept
  {
    return BoxNonInheritedData().Margin->Bottom();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginLeft() const noexcept
  {
    return BoxNonInheritedData().Margin->Left();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginRight() const noexcept
  {
    return BoxNonInheritedData().Margin->Right();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginTop() const noexcept
  {
    return BoxNonInheritedData().Margin->Top();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingBottom() const noexcept
  {
    return BoxNonInheritedData().Padding->Bottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingLeft() const noexcept
  {
    return BoxNonInheritedData().Padding->Left();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingRight() const noexcept
  {
    return BoxNonInheritedData().Padding->Right();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingTop() const noexcept
  {
    return BoxNonInheritedData().Padding->Top();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? MarginLeft() : MarginRight();
    }
    return writingMode.IsInlineTopToBottom() ? MarginTop() : MarginBottom();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginStart() const noexcept
  {
    return MarginStart(GetWritingMode());
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? MarginRight() : MarginLeft();
    }
    return writingMode.IsInlineTopToBottom() ? MarginBottom() : MarginTop();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginEnd() const noexcept
  {
    return MarginEnd(GetWritingMode());
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return MarginLeft();
      case FlowDirection::RightToLeft: return MarginRight();
      case FlowDirection::TopToBottom: return MarginTop();
      case FlowDirection::BottomToTop: return MarginBottom();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return MarginBottom();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginBefore() const noexcept
  {
    return MarginBefore(GetWritingMode());
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return MarginRight();
      case FlowDirection::RightToLeft: return MarginLeft();
      case FlowDirection::TopToBottom: return MarginBottom();
      case FlowDirection::BottomToTop: return MarginTop();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return MarginTop();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginAfter() const noexcept
  {
    return MarginAfter(GetWritingMode());
  }

  inline const css::computed::MarginEdge &
    ComputedStyle::MarginLogicalLeft(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return MarginLeft();
    }
    return MarginTop();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginLogicalLeft() const noexcept
  {
    return MarginLogicalLeft(GetWritingMode());
  }

  inline const css::computed::MarginEdge &
    ComputedStyle::MarginLogicalRight(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return MarginRight();
    }
    return MarginBottom();
  }

  inline const css::computed::MarginEdge &ComputedStyle::MarginLogicalRight() const noexcept
  {
    return MarginLogicalRight(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? PaddingLeft() : PaddingRight();
    }
    return writingMode.IsInlineTopToBottom() ? PaddingTop() : PaddingBottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingStart() const noexcept
  {
    return PaddingStart(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? PaddingRight() : PaddingLeft();
    }
    return writingMode.IsInlineTopToBottom() ? PaddingBottom() : PaddingTop();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingEnd() const noexcept
  {
    return PaddingEnd(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyle::PaddingBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return PaddingLeft();
      case FlowDirection::RightToLeft: return PaddingRight();
      case FlowDirection::TopToBottom: return PaddingTop();
      case FlowDirection::BottomToTop: return PaddingBottom();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return PaddingBottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingBefore() const noexcept
  {
    return PaddingBefore(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return PaddingRight();
      case FlowDirection::RightToLeft: return PaddingLeft();
      case FlowDirection::TopToBottom: return PaddingBottom();
      case FlowDirection::BottomToTop: return PaddingTop();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return PaddingTop();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingAfter() const noexcept
  {
    return PaddingAfter(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyle::PaddingLogicalLeft(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return PaddingLeft();
    }
    return PaddingTop();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingLogicalLeft() const noexcept
  {
    return PaddingLogicalLeft(GetWritingMode());
  }

  inline const css::computed::PaddingEdge &
    ComputedStyle::PaddingLogicalRight(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return PaddingRight();
    }
    return PaddingBottom();
  }

  inline const css::computed::PaddingEdge &ComputedStyle::PaddingLogicalRight() const noexcept
  {
    return PaddingLogicalRight(GetWritingMode());
  }

  inline const computed::MarginBox &ComputedStyle::GetMarginBox() const noexcept
  {
    return BoxNonInheritedData().Margin;
  }

  inline const computed::PaddingBox &ComputedStyle::GetPaddingBox() const noexcept
  {
    return BoxNonInheritedData().Padding;
  }

#pragma endregion

#pragma region Break

  inline css::computed::BoxDecorationBreak ComputedStyle::BoxDecorationBreak() const noexcept
  {
    return BreakNonInheritedData().BoxDecorationBreak;
  }

  inline css::computed::BreakBetween ComputedStyle::BreakAfter() const noexcept
  {
    return BreakNonInheritedData().BreakAfter;
  }

  inline css::computed::BreakBetween ComputedStyle::BreakBefore() const noexcept
  {
    return BreakNonInheritedData().BreakBefore;
  }

  inline css::computed::BreakInside ComputedStyle::BreakInside() const noexcept
  {
    return BreakNonInheritedData().BreakInside;
  }

  inline css::computed::Orphans ComputedStyle::Orphans() const noexcept
  {
    return BreakInheritedData().Orphans;
  }

  inline css::computed::Widows ComputedStyle::Widows() const noexcept
  {
    return BreakInheritedData().Widows;
  }

#pragma endregion

#pragma region Color

  inline bool ComputedStyle::HasExplicitlySetColor() const noexcept
  {
    return _inheritedFlags.HasExplicitlySetColor;
  }

  inline css::computed::Opacity ComputedStyle::Opacity() const noexcept
  {
    return ColorNonInheritedData().Opacity;
  }

#pragma endregion

#pragma region ColorAdjust

  inline css::computed::ColorScheme ComputedStyle::ColorScheme() const noexcept
  {
    return ColorAdjustInheritedData().ColorScheme;
  }

  inline bool ComputedStyle::HasExplicitlySetColorScheme() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetColorScheme;
  }

  inline css::computed::PrintColorAdjust ComputedStyle::PrintColorAdjust() const noexcept
  {
    return ColorAdjustInheritedData().PrintColorAdjust;
  }

#pragma endregion

#pragma region ColorHDR

  inline const css::computed::DynamicRangeLimit &ComputedStyle::DynamicRangeLimit() const noexcept
  {
    return ColorHDRInheritedData().DynamicRangeLimit;
  }

#pragma endregion

#pragma region Compositing

  inline css::computed::Isolation ComputedStyle::Isolation() const noexcept
  {
    return CompositingNonInheritedData().Isolation;
  }

  inline css::computed::MixBlendMode ComputedStyle::MixBlendMode() const noexcept
  {
    return CompositingNonInheritedData().MixBlendMode;
  }

#pragma endregion

#pragma region Contain

  inline css::computed::Contain ComputedStyle::Contain() const noexcept
  {
    return ContainNonInheritedData().Contain;
  }

  inline const css::computed::ContainerName &ComputedStyle::ContainerNames() const noexcept
  {
    return ContainNonInheritedData().ContainerNames;
  }

  inline css::computed::ContainerType ComputedStyle::ContainerType() const noexcept
  {
    return ContainNonInheritedData().ContainerType;
  }

  inline css::computed::ContentVisibility ComputedStyle::ContentVisibility() const noexcept
  {
    return ContainNonInheritedData().ContentVisibility;
  }

#pragma endregion

#pragma region Content

  inline const css::computed::Content &ComputedStyle::Content() const noexcept
  {
    return ContentNonInheritedData().Content;
  }

  inline const css::computed::Quotes &ComputedStyle::Quotes() const noexcept
  {
    return ContentInheritedData().Quotes;
  }

#pragma endregion

#pragma region CSS2

  inline css::computed::Clear ComputedStyle::Clear() const noexcept
  {
    return CSS2NonInheritedData().Clear;
  }

  inline css::computed::Float ComputedStyle::Floating() const noexcept
  {
    return CSS2NonInheritedData().Floating;
  }

  inline css::computed::ZIndex ComputedStyle::SpecifiedZIndex() const noexcept
  {
    return CSS2NonInheritedData().SpecifiedZIndex;
  }

#pragma endregion

#pragma region Display

  constexpr css::computed::Display ComputedStyle::Display() const noexcept
  {
    return DisplayNonInheritedData().EffectiveDisplay;
  }

  inline css::computed::Order ComputedStyle::Order() const noexcept
  {
    return DisplayNonInheritedData().Order;
  }

  inline css::computed::Visibility ComputedStyle::Visibility() const noexcept
  {
    return static_cast<css::computed::Visibility>(_inheritedFlags.Visibility);
  }

#pragma endregion

#pragma region FillStroke

  inline const css::computed::SVGPaint &ComputedStyle::Fill() const noexcept
  {
    return FillStrokeInheritedData().Fill;
  }

  inline css::computed::Opacity ComputedStyle::FillOpacity() const noexcept
  {
    return FillStrokeInheritedData().FillOpacity;
  }

  inline css::computed::FillRule ComputedStyle::FillRule() const noexcept
  {
    return FillStrokeInheritedData().FillRule;
  }

  inline const css::computed::SVGPaint &ComputedStyle::Stroke() const noexcept
  {
    return FillStrokeInheritedData().Stroke;
  }

  inline const css::computed::Color &ComputedStyle::StrokeColor() const noexcept
  {
    return FillStrokeInheritedData().StrokeColor;
  }

  inline bool ComputedStyle::HasExplicitlySetStrokeColor() const noexcept
  {
    return _inheritedData->HasExplicitlySetStrokeColor;
  }

  inline const css::computed::StrokeDasharray &ComputedStyle::StrokeDashArray() const noexcept
  {
    return FillStrokeInheritedData().StrokeDashArray;
  }

  inline const css::computed::StrokeDashoffset &ComputedStyle::StrokeDashOffset() const noexcept
  {
    return FillStrokeInheritedData().StrokeDashOffset;
  }

  inline css::computed::StrokeLinecap ComputedStyle::StrokeLinecap() const noexcept
  {
    return FillStrokeInheritedData().StrokeLinecap;
  }

  inline css::computed::StrokeLinejoin ComputedStyle::StrokeLinejoin() const noexcept
  {
    return FillStrokeInheritedData().StrokeLinejoin;
  }

  inline css::computed::StrokeMiterlimit ComputedStyle::StrokeMiterLimit() const noexcept
  {
    return FillStrokeInheritedData().StrokeMiterLimit;
  }

  inline css::computed::Opacity ComputedStyle::StrokeOpacity() const noexcept
  {
    return FillStrokeInheritedData().StrokeOpacity;
  }

  inline const css::computed::StrokeWidth &ComputedStyle::StrokeWidth() const noexcept
  {
    return FillStrokeInheritedData().StrokeWidth;
  }

  inline bool ComputedStyle::HasExplicitlySetStrokeWidth() const noexcept
  {
    return _inheritedData->HasExplicitlySetStrokeWidth;
  }

#pragma endregion

#pragma region FilterEffects

  inline const css::computed::Filter &ComputedStyle::BackdropFilter() const noexcept
  {
    return FilterEffectsNonInheritedData().BackdropFilter;
  }

  inline css::computed::ColorInterpolation ComputedStyle::ColorInterpolationFilters() const noexcept
  {
    return FilterEffectsInheritedData().ColorInterpolationFilters;
  }

  inline const css::computed::Filter &ComputedStyle::Filter() const noexcept
  {
    return FilterEffectsNonInheritedData().Filter;
  }

  inline const css::computed::Color &ComputedStyle::FloodColor() const noexcept
  {
    return FilterEffectsNonInheritedData().FloodColor;
  }

  inline css::computed::Opacity ComputedStyle::FloodOpacity() const noexcept
  {
    return FilterEffectsNonInheritedData().FloodOpacity;
  }

  inline const css::computed::Color &ComputedStyle::LightingColor() const noexcept
  {
    return FilterEffectsNonInheritedData().LightingColor;
  }

#pragma endregion

#pragma region Flexbox

  inline const css::computed::FlexBasis &ComputedStyle::FlexBasis() const noexcept
  {
    return FlexboxNonInheritedData().FlexBasis;
  }

  inline css::computed::FlexDirection ComputedStyle::FlexDirection() const noexcept
  {
    return FlexboxNonInheritedData().FlexDirection;
  }

  inline css::computed::FlexGrow ComputedStyle::FlexGrow() const noexcept
  {
    return FlexboxNonInheritedData().FlexGrow;
  }

  inline css::computed::FlexShrink ComputedStyle::FlexShrink() const noexcept
  {
    return FlexboxNonInheritedData().FlexShrink;
  }

  inline css::computed::FlexWrap ComputedStyle::FlexWrap() const noexcept
  {
    return FlexboxNonInheritedData().FlexWrap;
  }

#pragma endregion

#pragma region Fonts

  inline computed::FontFamily ComputedStyle::FontFamily() const noexcept
  {
    return {List<CSSOMStringAtom> {GetFontDescription().Families}, GetFontDescription().IsSpecifiedFont};
  }

  inline computed::FontFeatureSettings ComputedStyle::FontFeatureSettings() const noexcept
  {
    return GetFontDescription().FeatureSettings;
  }

  inline computed::FontKerning ComputedStyle::FontKerning() const noexcept
  {
    return ConvertFromPlatform<computed::FontKerning>(GetFontDescription().FontKerning);
  }

  inline computed::FontOpticalSizing ComputedStyle::FontOpticalSizing() const noexcept
  {
    return ConvertFromPlatform<computed::FontOpticalSizing>(GetFontDescription().OpticalSizing);
  }

  inline computed::FontPalette ComputedStyle::FontPalette() const noexcept
  {
    return GetFontDescription().Palette;
  }

  inline computed::FontSize ComputedStyle::SpecifiedFontSize() const noexcept
  {
    return computed::FontSize {GetFontDescription().SpecifiedSize};
  }

  inline computed::FontSizeAdjust ComputedStyle::FontSizeAdjust() const noexcept
  {
    return GetFontDescription().SizeAdjust;
  }

  inline computed::FontStyle ComputedStyle::FontStyle() const noexcept
  {
    return {GetFontDescription().Selection.Slope, GetFontDescription().StyleAxis};
  }

  inline computed::FontSynthesisSmallCaps ComputedStyle::FontSynthesisSmallCaps() const noexcept
  {
    return ConvertFromPlatform<computed::FontSynthesisSmallCaps>(GetFontDescription().Synthesis.SmallCaps);
  }

  inline computed::FontSynthesisStyle ComputedStyle::FontSynthesisStyle() const noexcept
  {
    return ConvertFromPlatform<computed::FontSynthesisStyle>(GetFontDescription().Synthesis.Style);
  }

  inline computed::FontSynthesisWeight ComputedStyle::FontSynthesisWeight() const noexcept
  {
    return ConvertFromPlatform<computed::FontSynthesisWeight>(GetFontDescription().Synthesis.Weight);
  }

  inline computed::FontVariantAlternates ComputedStyle::FontVariantAlternates() const noexcept
  {
    return GetFontDescription().Variants.Alternates;
  }

  inline computed::FontVariantCaps ComputedStyle::FontVariantCaps() const noexcept
  {
    return ConvertFromPlatform<computed::FontVariantCaps>(GetFontDescription().Variants.Caps);
  }

  inline computed::FontVariantEastAsian ComputedStyle::FontVariantEastAsian() const noexcept
  {
    return GetFontDescription().Variants.EastAsian();
  }

  inline computed::FontVariantEmoji ComputedStyle::FontVariantEmoji() const noexcept
  {
    return ConvertFromPlatform<computed::FontVariantEmoji>(GetFontDescription().Variants.Emoji);
  }

  inline computed::FontVariantLigatures ComputedStyle::FontVariantLigatures() const noexcept
  {
    return GetFontDescription().Variants.Ligatures();
  }

  inline computed::FontVariantNumeric ComputedStyle::FontVariantNumeric() const noexcept
  {
    return GetFontDescription().Variants.Numeric();
  }

  inline computed::FontVariantPosition ComputedStyle::FontVariantPosition() const noexcept
  {
    return ConvertFromPlatform<computed::FontVariantPosition>(GetFontDescription().Variants.Position);
  }

  inline computed::FontVariationSettings ComputedStyle::FontVariationSettings() const noexcept
  {
    return GetFontDescription().VariationSettings;
  }

  inline computed::FontWeight ComputedStyle::FontWeight() const noexcept
  {
    return GetFontDescription().Selection.Weight;
  }

  inline computed::FontWidth ComputedStyle::FontWidth() const noexcept
  {
    return GetFontDescription().Selection.Width;
  }

#pragma endregion

#pragma region Forms

  inline css::computed::FieldSizing ComputedStyle::FieldSizing() const noexcept
  {
    return FormsNonInheritedData().FieldSizing;
  }

  inline css::computed::InputSecurity ComputedStyle::InputSecurity() const noexcept
  {
    return FormsNonInheritedData().InputSecurity;
  }

#pragma endregion

#pragma region Gaps

  inline const css::computed::GapGutter &ComputedStyle::ColumnGap() const noexcept
  {
    return GapsNonInheritedData().ColumnGap;
  }

  inline const css::computed::GapGutter &ComputedStyle::RowGap() const noexcept
  {
    return GapsNonInheritedData().RowGap;
  }

#pragma endregion

#pragma region Grid

  inline const css::computed::FitTolerance &ComputedStyle::FitTolerance() const noexcept
  {
    return GridNonInheritedData().FitTolerance;
  }

  inline const css::computed::GridTrackSizes &ComputedStyle::GridAutoColumns() const noexcept
  {
    return GridNonInheritedData().GridAutoColumns;
  }

  inline css::computed::GridAutoFlow ComputedStyle::GridAutoFlow() const noexcept
  {
    return GridNonInheritedData().GridAutoFlow;
  }

  inline const css::computed::GridTrackSizes &ComputedStyle::GridAutoRows() const noexcept
  {
    return GridNonInheritedData().GridAutoRows;
  }

  inline const css::computed::GridPosition &ComputedStyle::GridItemColumnEnd() const noexcept
  {
    return GridNonInheritedData().GridItemColumnEnd;
  }

  inline const css::computed::GridPosition &ComputedStyle::GridItemColumnStart() const noexcept
  {
    return GridNonInheritedData().GridItemColumnStart;
  }

  inline const css::computed::GridPosition &ComputedStyle::GridItemRowEnd() const noexcept
  {
    return GridNonInheritedData().GridItemRowEnd;
  }

  inline const css::computed::GridPosition &ComputedStyle::GridItemRowStart() const noexcept
  {
    return GridNonInheritedData().GridItemRowStart;
  }

  inline const css::computed::GridTemplateAreas &ComputedStyle::GridTemplateAreas() const noexcept
  {
    return GridNonInheritedData().GridTemplateAreas;
  }

  inline const css::computed::GridTemplateList &ComputedStyle::GridTemplateColumns() const noexcept
  {
    return GridNonInheritedData().GridTemplateColumns;
  }

  inline const css::computed::GridTemplateList &ComputedStyle::GridTemplateRows() const noexcept
  {
    return GridNonInheritedData().GridTemplateRows;
  }

  inline const computed::GapGutter &ComputedStyle::Gap(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? ColumnGap() : RowGap();
  }

  inline const computed::GridTrackSizes &
    ComputedStyle::GridAutoList(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridAutoColumns() : GridAutoRows();
  }

  inline const computed::GridTemplateList &
    ComputedStyle::GridTemplateList(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridTemplateColumns() : GridTemplateRows();
  }

  inline const computed::GridPosition &
    ComputedStyle::GridItemStart(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridItemColumnStart() : GridItemRowStart();
  }

  inline const computed::GridPosition &
    ComputedStyle::GridItemEnd(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridItemColumnEnd() : GridItemRowEnd();
  }

#pragma endregion

#pragma region Images

  inline css::computed::ImageOrientation ComputedStyle::ImageOrientation() const noexcept
  {
    return ImagesInheritedData().ImageOrientation;
  }

  inline css::computed::ImageRendering ComputedStyle::ImageRendering() const noexcept
  {
    return ImagesInheritedData().ImageRendering;
  }

  inline css::computed::ObjectFit ComputedStyle::ObjectFit() const noexcept
  {
    return ImagesNonInheritedData().ObjectFit;
  }

  inline const css::computed::ObjectPosition &ComputedStyle::ObjectPosition() const noexcept
  {
    return ImagesNonInheritedData().ObjectPosition;
  }

#pragma endregion

#pragma region Inline

  inline css::computed::AlignmentBaseline ComputedStyle::AlignmentBaseline() const noexcept
  {
    return InlineNonInheritedData().AlignmentBaseline;
  }

  inline const css::computed::BaselineShift &ComputedStyle::BaselineShift() const noexcept
  {
    return InlineNonInheritedData().BaselineShift;
  }

  inline css::computed::DominantBaseline ComputedStyle::DominantBaseline() const noexcept
  {
    return InlineInheritedData().DominantBaseline;
  }

  inline const css::computed::InitialLetter &ComputedStyle::InitialLetter() const noexcept
  {
    return InlineNonInheritedData().InitialLetter;
  }

  inline css::computed::LineFitEdge ComputedStyle::LineFitEdge() const noexcept
  {
    return InlineInheritedData().LineFitEdge;
  }

  inline const css::computed::LineHeight &ComputedStyle::LineHeight() const noexcept
  {
    return InlineInheritedData().LineHeight;
  }

  inline css::computed::TextBoxEdge ComputedStyle::TextBoxEdge() const noexcept
  {
    return InlineInheritedData().TextBoxEdge;
  }

  inline css::computed::TextBoxTrim ComputedStyle::TextBoxTrim() const noexcept
  {
    return InlineNonInheritedData().TextBoxTrim;
  }

  inline const css::computed::VerticalAlign &ComputedStyle::VerticalAlign() const noexcept
  {
    return InlineNonInheritedData().VerticalAlign;
  }

#pragma endregion

#pragma region Lists

  inline const css::computed::CounterIncrement &ComputedStyle::CounterIncrement() const noexcept
  {
    return ListsNonInheritedData().Counters.Increment;
  }

  inline const css::computed::CounterReset &ComputedStyle::CounterReset() const noexcept
  {
    return ListsNonInheritedData().Counters.Reset;
  }

  inline const css::computed::CounterSet &ComputedStyle::CounterSet() const noexcept
  {
    return ListsNonInheritedData().Counters.Set;
  }

  inline const css::computed::ImageOrNone &ComputedStyle::ListStyleImage() const noexcept
  {
    return ListsInheritedData().ListStyleImage;
  }

  inline css::computed::ListStylePosition ComputedStyle::ListStylePosition() const noexcept
  {
    return ListsInheritedData().ListStylePosition;
  }

  inline const css::computed::ListStyleType &ComputedStyle::ListStyleType() const noexcept
  {
    return ListsInheritedData().ListStyleType;
  }

#pragma endregion

#pragma region Masking

  inline const css::computed::Clip &ComputedStyle::Clip() const noexcept
  {
    return MaskingNonInheritedData().Clip;
  }

  inline const css::computed::ClipPath &ComputedStyle::ClipPath() const noexcept
  {
    return MaskingNonInheritedData().ClipPath;
  }

  inline css::computed::ClipRule ComputedStyle::ClipRule() const noexcept
  {
    return MaskingInheritedData().ClipRule;
  }

  inline const css::computed::MaskBorderOutset &ComputedStyle::MaskBorderOutset() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Outset;
  }

  inline const css::computed::MaskBorderRepeat &ComputedStyle::MaskBorderRepeat() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Repeat;
  }

  inline const css::computed::MaskBorderSlice &ComputedStyle::MaskBorderSlice() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Slice;
  }

  inline const css::computed::MaskBorderSource &ComputedStyle::MaskBorderSource() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Source;
  }

  inline const css::computed::MaskBorderWidth &ComputedStyle::MaskBorderWidth() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder.Width;
  }

  inline css::computed::MaskType ComputedStyle::MaskType() const noexcept
  {
    return MaskingNonInheritedData().MaskType;
  }

  inline const computed::MaskLayers &ComputedStyle::MaskLayers() const noexcept
  {
    return MaskingNonInheritedData().MaskLayers;
  }

  inline const computed::MaskBorder &ComputedStyle::MaskBorder() const noexcept
  {
    return MaskingNonInheritedData().MaskBorder;
  }

#pragma endregion

#pragma region MathML

  inline css::computed::MathDepth ComputedStyle::MathDepth() const noexcept
  {
    return MathMLInheritedData().MathDepth;
  }

  inline css::computed::MathShift ComputedStyle::MathShift() const noexcept
  {
    return MathMLInheritedData().MathShift;
  }

  inline css::computed::MathStyle ComputedStyle::MathStyle() const noexcept
  {
    return MathMLInheritedData().MathStyle;
  }

#pragma endregion

#pragma region Motion

  inline const css::computed::OffsetAnchor &ComputedStyle::OffsetAnchor() const noexcept
  {
    return MotionNonInheritedData().OffsetAnchor;
  }

  inline const css::computed::OffsetDistance &ComputedStyle::OffsetDistance() const noexcept
  {
    return MotionNonInheritedData().OffsetDistance;
  }

  inline const css::computed::OffsetPath &ComputedStyle::OffsetPath() const noexcept
  {
    return MotionNonInheritedData().OffsetPath;
  }

  inline const css::computed::OffsetPosition &ComputedStyle::OffsetPosition() const noexcept
  {
    return MotionNonInheritedData().OffsetPosition;
  }

  inline const css::computed::OffsetRotate &ComputedStyle::OffsetRotate() const noexcept
  {
    return MotionNonInheritedData().OffsetRotate;
  }

#pragma endregion

#pragma region Multicol

  inline css::computed::ColumnCount ComputedStyle::ColumnCount() const noexcept
  {
    return MulticolNonInheritedData().ColumnCount;
  }

  inline css::computed::ColumnFill ComputedStyle::ColumnFill() const noexcept
  {
    return MulticolNonInheritedData().ColumnFill;
  }

  inline const css::computed::Color &ComputedStyle::ColumnRuleColor() const noexcept
  {
    return MulticolNonInheritedData().ColumnRuleColor;
  }

  inline css::computed::BorderStyle ComputedStyle::ColumnRuleStyle() const noexcept
  {
    return MulticolNonInheritedData().ColumnRuleStyle;
  }

  inline computed::LineWidth ComputedStyle::ColumnRuleWidth() const noexcept
  {
    // Computed value: 0 if `column-rule-style` is `none` or `hidden`.
    // @see https://drafts.csswg.org/css-multicol-1/#crw
    if (ColumnRuleStyle() <= computed::BorderStyle::Hidden)
    {
      return computed::LineWidth {0_css_px};
    }
    return MulticolNonInheritedData().ColumnRuleWidth;
  }

  inline css::computed::ColumnSpan ComputedStyle::ColumnSpan() const noexcept
  {
    return MulticolNonInheritedData().ColumnSpan;
  }

  inline css::computed::ColumnWidth ComputedStyle::ColumnWidth() const noexcept
  {
    return MulticolNonInheritedData().ColumnWidth;
  }

#pragma endregion

#pragma region Overflow

  inline const css::computed::BlockEllipsis &ComputedStyle::BlockEllipsis() const noexcept
  {
    return OverflowInheritedData().BlockEllipsis;
  }

  inline css::computed::OverflowContinue ComputedStyle::OverflowContinue() const noexcept
  {
    return OverflowNonInheritedData().OverflowContinue;
  }

  inline css::computed::MaxLines ComputedStyle::MaxLines() const noexcept
  {
    return OverflowNonInheritedData().MaxLines;
  }

  inline css::computed::ScrollBehavior ComputedStyle::ScrollBehavior() const noexcept
  {
    return OverflowNonInheritedData().ScrollBehavior;
  }

  inline const css::computed::ScrollbarGutter &ComputedStyle::ScrollbarGutter() const noexcept
  {
    return OverflowNonInheritedData().ScrollbarGutter;
  }

  inline css::computed::TextOverflow ComputedStyle::TextOverflow() const noexcept
  {
    return OverflowNonInheritedData().TextOverflow;
  }

  inline css::computed::Overflow ComputedStyle::OverflowX() const noexcept
  {
    return OverflowNonInheritedData().OverflowX;
  }

  inline css::computed::Overflow ComputedStyle::OverflowY() const noexcept
  {
    return OverflowNonInheritedData().OverflowY;
  }

#pragma endregion

#pragma region Overscroll

  inline css::computed::OverscrollBehavior ComputedStyle::OverscrollBehaviorX() const noexcept
  {
    return OverscrollNonInheritedData().OverscrollBehaviorX;
  }

  inline css::computed::OverscrollBehavior ComputedStyle::OverscrollBehaviorY() const noexcept
  {
    return OverscrollNonInheritedData().OverscrollBehaviorY;
  }

#pragma endregion

#pragma region PointerEvents

  inline css::computed::TouchAction ComputedStyle::TouchAction() const noexcept
  {
    return PointerEventsNonInheritedData().TouchAction;
  }

#pragma endregion

#pragma region Position

  inline css::computed::Overlay ComputedStyle::Overlay() const noexcept
  {
    return PositionNonInheritedData().Overlay;
  }

  inline css::computed::PositionType ComputedStyle::Position() const noexcept
  {
    return PositionNonInheritedData().Position;
  }

  inline const css::computed::InsetEdge &ComputedStyle::Bottom() const noexcept
  {
    return PositionNonInheritedData().Inset->Bottom();
  }

  inline const css::computed::InsetEdge &ComputedStyle::Left() const noexcept
  {
    return PositionNonInheritedData().Inset->Left();
  }

  inline const css::computed::InsetEdge &ComputedStyle::Right() const noexcept
  {
    return PositionNonInheritedData().Inset->Right();
  }

  inline const css::computed::InsetEdge &ComputedStyle::Top() const noexcept
  {
    return PositionNonInheritedData().Inset->Top();
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetStart(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? Left() : Right();
    }
    return writingMode.IsInlineTopToBottom() ? Top() : Bottom();
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetStart() const noexcept
  {
    return InsetStart(GetWritingMode());
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetEnd(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? Right() : Left();
    }
    return writingMode.IsInlineTopToBottom() ? Bottom() : Top();
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetEnd() const noexcept
  {
    return InsetEnd(GetWritingMode());
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetBefore(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return Left();
      case FlowDirection::RightToLeft: return Right();
      case FlowDirection::TopToBottom: return Top();
      case FlowDirection::BottomToTop: return Bottom();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return Bottom();
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetBefore() const noexcept
  {
    return InsetBefore(GetWritingMode());
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetAfter(WritingMode writingMode) const noexcept
  {
    switch (writingMode.BlockDirection())
    {
      case FlowDirection::LeftToRight: return Right();
      case FlowDirection::RightToLeft: return Left();
      case FlowDirection::TopToBottom: return Bottom();
      case FlowDirection::BottomToTop: return Top();
    }
    krys_debug_assert_msg(false, "Unexpected block direction");
    return Top();
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetAfter() const noexcept
  {
    return InsetAfter(GetWritingMode());
  }

  inline const css::computed::InsetEdge &
    ComputedStyle::InsetLogicalLeft(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return Left();
    }
    return Top();
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetLogicalLeft() const noexcept
  {
    return InsetLogicalLeft(GetWritingMode());
  }

  inline const css::computed::InsetEdge &
    ComputedStyle::InsetLogicalRight(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return Right();
    }
    return Bottom();
  }

  inline const css::computed::InsetEdge &ComputedStyle::InsetLogicalRight() const noexcept
  {
    return InsetLogicalRight(GetWritingMode());
  }

#pragma endregion

#pragma region Rhythm

  inline css::computed::BlockStepAlign ComputedStyle::BlockStepAlign() const noexcept
  {
    return RhythmNonInheritedData().BlockStepAlign;
  }

  inline css::computed::BlockStepInsert ComputedStyle::BlockStepInsert() const noexcept
  {
    return RhythmNonInheritedData().BlockStepInsert;
  }

  inline css::computed::BlockStepRound ComputedStyle::BlockStepRound() const noexcept
  {
    return RhythmNonInheritedData().BlockStepRound;
  }

  inline const css::computed::BlockStepSize &ComputedStyle::BlockStepSize() const noexcept
  {
    return RhythmNonInheritedData().BlockStepSize;
  }

#pragma endregion

#pragma region Ruby

  inline css::computed::RubyPosition ComputedStyle::RubyPosition() const noexcept
  {
    return RubyInheritedData().RubyPosition;
  }

  inline css::computed::RubyAlign ComputedStyle::RubyAlign() const noexcept
  {
    return RubyInheritedData().RubyAlign;
  }

  inline css::computed::RubyOverhang ComputedStyle::RubyOverhang() const noexcept
  {
    return RubyInheritedData().RubyOverhang;
  }

#pragma endregion

#pragma region ScrollAnchoring

  inline css::computed::OverflowAnchor ComputedStyle::OverflowAnchor() const noexcept
  {
    return ScrollAnchoringNonInheritedData().OverflowAnchor;
  }

#pragma endregion

#pragma region ScrollAnimations

  inline const css::computed::ProgressTimelineAxes &ComputedStyle::ScrollTimelineAxes() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ScrollTimelineAxes;
  }

  inline const css::computed::ProgressTimelineNames &ComputedStyle::ScrollTimelineNames() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ScrollTimelineNames;
  }

  inline const css::computed::NameScope &ComputedStyle::TimelineScope() const noexcept
  {
    return ScrollAnimationsNonInheritedData().TimelineScope;
  }

  inline const css::computed::ProgressTimelineAxes &ComputedStyle::ViewTimelineAxes() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ViewTimelineAxes;
  }

  inline const css::computed::ViewTimelineInset &ComputedStyle::ViewTimelineInsets() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ViewTimelineInsets;
  }

  inline const css::computed::ProgressTimelineNames &ComputedStyle::ViewTimelineNames() const noexcept
  {
    return ScrollAnimationsNonInheritedData().ViewTimelineNames;
  }

  inline const computed::ScrollTimelines &ComputedStyle::GetScrollTimelines() const noexcept
  {
    return UsedScrollAnimationsNonInheritedData().ScrollTimelines;
  }

  inline const computed::ViewTimelines &ComputedStyle::GetViewTimelines() const noexcept
  {
    return UsedScrollAnimationsNonInheritedData().ViewTimelines;
  }

#pragma endregion

#pragma region Scrollbars

  inline const css::computed::ScrollbarColor &ComputedStyle::ScrollbarColor() const noexcept
  {
    return ScrollbarsInheritedData().ScrollbarColor;
  }

  inline css::computed::ScrollbarWidth ComputedStyle::ScrollbarWidth() const noexcept
  {
    return ScrollbarsNonInheritedData().ScrollbarWidth;
  }

#pragma endregion

#pragma region ScrollSnap

  inline const css::computed::ScrollSnapAlign &ComputedStyle::ScrollSnapAlign() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollSnapAlign;
  }

  inline css::computed::ScrollSnapStop ComputedStyle::ScrollSnapStop() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollSnapStop;
  }

  inline const css::computed::ScrollSnapType &ComputedStyle::ScrollSnapType() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollSnapType;
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyle::ScrollMarginBottom() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin->Bottom();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyle::ScrollMarginLeft() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin->Left();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyle::ScrollMarginRight() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin->Right();
  }

  inline const css::computed::ScrollMarginEdge &ComputedStyle::ScrollMarginTop() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin->Top();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyle::ScrollPaddingBottom() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding->Bottom();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyle::ScrollPaddingLeft() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding->Left();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyle::ScrollPaddingRight() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding->Right();
  }

  inline const css::computed::ScrollPaddingEdge &ComputedStyle::ScrollPaddingTop() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding->Top();
  }

  inline const computed::ScrollMarginBox &ComputedStyle::GetScrollMarginBox() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollMargin;
  }

  inline const computed::ScrollPaddingBox &ComputedStyle::GetScrollPaddingBox() const noexcept
  {
    return ScrollSnapNonInheritedData().ScrollPadding;
  }

#pragma endregion

#pragma region Shapes

  inline css::computed::ShapeImageThreshold ComputedStyle::ShapeImageThreshold() const noexcept
  {
    return ShapesNonInheritedData().ShapeImageThreshold;
  }

  inline const css::computed::ShapeMargin &ComputedStyle::ShapeMargin() const noexcept
  {
    return ShapesNonInheritedData().ShapeMargin;
  }

  inline const css::computed::ShapeOutside &ComputedStyle::ShapeOutside() const noexcept
  {
    return ShapesNonInheritedData().ShapeOutside;
  }

#pragma endregion

#pragma region Sizing

  inline const css::computed::AspectRatio &ComputedStyle::AspectRatio() const noexcept
  {
    return SizingNonInheritedData().AspectRatio;
  }

  inline css::computed::BoxSizing ComputedStyle::BoxSizing() const noexcept
  {
    return SizingNonInheritedData().BoxSizing;
  }

  inline const css::computed::ContainIntrinsicSize &ComputedStyle::ContainIntrinsicHeight() const noexcept
  {
    return SizingNonInheritedData().ContainIntrinsicHeight;
  }

  inline const css::computed::ContainIntrinsicSize &ComputedStyle::ContainIntrinsicWidth() const noexcept
  {
    return SizingNonInheritedData().ContainIntrinsicWidth;
  }

  inline const css::computed::PreferredSize &ComputedStyle::Height() const noexcept
  {
    return SizingNonInheritedData().Height;
  }

  inline const css::computed::MaximumSize &ComputedStyle::MaxHeight() const noexcept
  {
    return SizingNonInheritedData().MaxHeight;
  }

  inline const css::computed::MaximumSize &ComputedStyle::MaxWidth() const noexcept
  {
    return SizingNonInheritedData().MaxWidth;
  }

  inline const css::computed::MinimumSize &ComputedStyle::MinHeight() const noexcept
  {
    return SizingNonInheritedData().MinHeight;
  }

  inline const css::computed::MinimumSize &ComputedStyle::MinWidth() const noexcept
  {
    return SizingNonInheritedData().MinWidth;
  }

  inline const css::computed::PreferredSize &ComputedStyle::Width() const noexcept
  {
    return SizingNonInheritedData().Width;
  }

  inline const css::computed::PreferredSize &
    ComputedStyle::LogicalWidth(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? Width() : Height();
  }

  inline const css::computed::PreferredSize &ComputedStyle::LogicalWidth() const noexcept
  {
    return LogicalWidth(GetWritingMode());
  }

  inline const css::computed::PreferredSize &
    ComputedStyle::LogicalHeight(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? Height() : Width();
  }

  inline const css::computed::PreferredSize &ComputedStyle::LogicalHeight() const noexcept
  {
    return LogicalHeight(GetWritingMode());
  }

  inline const css::computed::MaximumSize &
    ComputedStyle::LogicalMaxWidth(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? MaxWidth() : MaxHeight();
  }

  inline const css::computed::MaximumSize &ComputedStyle::LogicalMaxWidth() const noexcept
  {
    return LogicalMaxWidth(GetWritingMode());
  }

  inline const css::computed::MaximumSize &
    ComputedStyle::LogicalMaxHeight(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? MaxHeight() : MaxWidth();
  }

  inline const css::computed::MaximumSize &ComputedStyle::LogicalMaxHeight() const noexcept
  {
    return LogicalMaxHeight(GetWritingMode());
  }

  inline const css::computed::MinimumSize &
    ComputedStyle::LogicalMinWidth(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? MinWidth() : MinHeight();
  }

  inline const css::computed::MinimumSize &ComputedStyle::LogicalMinWidth() const noexcept
  {
    return LogicalMinWidth(GetWritingMode());
  }

  inline const css::computed::MinimumSize &
    ComputedStyle::LogicalMinHeight(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? MinHeight() : MinWidth();
  }

  inline const css::computed::MinimumSize &ComputedStyle::LogicalMinHeight() const noexcept
  {
    return LogicalMinHeight(GetWritingMode());
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyle::LogicalContainIntrinsicWidth(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? ContainIntrinsicWidth() : ContainIntrinsicHeight();
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyle::LogicalContainIntrinsicWidth() const noexcept
  {
    return LogicalContainIntrinsicWidth(GetWritingMode());
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyle::LogicalContainIntrinsicHeight(WritingMode writingMode) const noexcept
  {
    return writingMode.IsHorizontal() ? ContainIntrinsicHeight() : ContainIntrinsicWidth();
  }

  inline const css::computed::ContainIntrinsicSize &
    ComputedStyle::LogicalContainIntrinsicHeight() const noexcept
  {
    return LogicalContainIntrinsicHeight(GetWritingMode());
  }

  inline computed::Number<NonNegative> ComputedStyle::AspectRatioLogicalWidth() const noexcept
  {
    const auto &ratio = AspectRatio();
    return GetWritingMode().IsHorizontal() ? ratio.Width() : ratio.Height();
  }

  inline computed::Number<NonNegative> ComputedStyle::AspectRatioLogicalHeight() const noexcept
  {
    const auto &ratio = AspectRatio();
    return GetWritingMode().IsHorizontal() ? ratio.Height() : ratio.Width();
  }

  inline double ComputedStyle::LogicalAspectRatio() const noexcept
  {
    auto ratio = AspectRatio().TryRatio();
    krys_debug_assert(ratio);
    auto widthOverHeight = ratio->Numerator.Value / ratio->Denominator.Value;
    return GetWritingMode().IsHorizontal() ? widthOverHeight : 1 / widthOverHeight;
  }

  inline computed::BoxSizing ComputedStyle::BoxSizingForAspectRatio() const noexcept
  {
    return AspectRatio().IsAutoAndRatio() ? computed::BoxSizing::ContentBox : BoxSizing();
  }

#pragma endregion

#pragma region Speech

  inline css::computed::SpeakAs ComputedStyle::SpeakAs() const noexcept
  {
    return SpeechInheritedData().SpeakAs;
  }

#pragma endregion

#pragma region SVG

  inline computed::TextRendering ComputedStyle::TextRendering() const noexcept
  {
    return ConvertFromPlatform<computed::TextRendering>(GetFontDescription().RenderingMode);
  }

  inline css::computed::ColorInterpolation ComputedStyle::ColorInterpolation() const noexcept
  {
    return SVGInheritedData().ColorInterpolation;
  }

  inline const css::computed::SVGCenterCoordinateComponent &ComputedStyle::Cx() const noexcept
  {
    return SVGNonInheritedData().Cx;
  }

  inline const css::computed::SVGCenterCoordinateComponent &ComputedStyle::Cy() const noexcept
  {
    return SVGNonInheritedData().Cy;
  }

  inline const css::computed::SVGMarkerResource &ComputedStyle::MarkerEnd() const noexcept
  {
    return SVGInheritedData().MarkerEnd;
  }

  inline const css::computed::SVGMarkerResource &ComputedStyle::MarkerMid() const noexcept
  {
    return SVGInheritedData().MarkerMid;
  }

  inline const css::computed::SVGMarkerResource &ComputedStyle::MarkerStart() const noexcept
  {
    return SVGInheritedData().MarkerStart;
  }

  inline css::computed::PaintOrder ComputedStyle::PaintOrder() const noexcept
  {
    return SVGInheritedData().PaintOrder;
  }

  inline const css::computed::SVGRadiusComponent &ComputedStyle::Rx() const noexcept
  {
    return SVGNonInheritedData().Rx;
  }

  inline const css::computed::SVGRadiusComponent &ComputedStyle::Ry() const noexcept
  {
    return SVGNonInheritedData().Ry;
  }

  inline css::computed::ShapeRendering ComputedStyle::ShapeRendering() const noexcept
  {
    return SVGInheritedData().ShapeRendering;
  }

  inline const css::computed::Color &ComputedStyle::StopColor() const noexcept
  {
    return SVGNonInheritedData().StopColor;
  }

  inline css::computed::Opacity ComputedStyle::StopOpacity() const noexcept
  {
    return SVGNonInheritedData().StopOpacity;
  }

  inline css::computed::TextAnchor ComputedStyle::TextAnchor() const noexcept
  {
    return SVGInheritedData().TextAnchor;
  }

  inline css::computed::VectorEffect ComputedStyle::VectorEffect() const noexcept
  {
    return SVGNonInheritedData().VectorEffect;
  }

#pragma endregion

#pragma region Tables

  inline css::computed::BorderCollapse ComputedStyle::BorderCollapse() const noexcept
  {
    return TablesInheritedData().BorderCollapse;
  }

  inline const css::computed::BorderSpacing &ComputedStyle::BorderSpacing() const noexcept
  {
    return TablesInheritedData().BorderSpacing;
  }

  inline css::computed::CaptionSide ComputedStyle::CaptionSide() const noexcept
  {
    return TablesInheritedData().CaptionSide;
  }

  inline css::computed::EmptyCells ComputedStyle::EmptyCells() const noexcept
  {
    return TablesInheritedData().EmptyCells;
  }

  inline css::computed::TableLayout ComputedStyle::TableLayout() const noexcept
  {
    return TablesNonInheritedData().TableLayout;
  }

#pragma endregion

#pragma region Text

  inline computed::ContentLanguage ComputedStyle::Locale() const noexcept
  {
    return GetFontDescription().Locale.Specified();
  }

  inline const css::computed::LetterSpacing &ComputedStyle::ComputedLetterSpacing() const noexcept
  {
    return FontsInheritedData().FontData->LetterSpacing;
  }

  inline computed::TextAutospace ComputedStyle::TextAutospace() const noexcept
  {
    return GetFontDescription().Autospace;
  }

  inline computed::TextSpacingTrim ComputedStyle::TextSpacingTrim() const noexcept
  {
    return GetFontDescription().SpacingTrim;
  }

  inline const css::computed::WordSpacing &ComputedStyle::ComputedWordSpacing() const noexcept
  {
    return FontsInheritedData().FontData->WordSpacing;
  }

  inline css::computed::HangingPunctuation ComputedStyle::HangingPunctuation() const noexcept
  {
    return TextInheritedData().HangingPunctuation;
  }

  inline const css::computed::HyphenateCharacter &ComputedStyle::HyphenateCharacter() const noexcept
  {
    return TextInheritedData().HyphenateCharacter;
  }

  inline css::computed::HyphenateLimitChars ComputedStyle::HyphenateLimitChars() const noexcept
  {
    return TextInheritedData().HyphenateLimitChars;
  }

  inline css::computed::HyphenateLimitLines ComputedStyle::HyphenateLimitLines() const noexcept
  {
    return TextInheritedData().HyphenateLimitLines;
  }

  inline css::computed::Hyphens ComputedStyle::Hyphens() const noexcept
  {
    return TextInheritedData().Hyphens;
  }

  inline css::computed::LineBreak ComputedStyle::LineBreak() const noexcept
  {
    return TextInheritedData().LineBreak;
  }

  inline css::computed::OverflowWrap ComputedStyle::OverflowWrap() const noexcept
  {
    return TextInheritedData().OverflowWrap;
  }

  inline const css::computed::TabSize &ComputedStyle::TabSize() const noexcept
  {
    return TextInheritedData().TabSize;
  }

  inline css::computed::TextAlign ComputedStyle::TextAlign() const noexcept
  {
    return TextInheritedData().TextAlign;
  }

  inline css::computed::TextAlignLast ComputedStyle::TextAlignLast() const noexcept
  {
    return TextInheritedData().TextAlignLast;
  }

  inline css::computed::TextGroupAlign ComputedStyle::TextGroupAlign() const noexcept
  {
    return TextNonInheritedData().TextGroupAlign;
  }

  inline const css::computed::TextIndent &ComputedStyle::TextIndent() const noexcept
  {
    return TextInheritedData().TextIndent;
  }

  inline css::computed::TextJustify ComputedStyle::TextJustify() const noexcept
  {
    return TextInheritedData().TextJustify;
  }

  inline css::computed::TextTransform ComputedStyle::TextTransform() const noexcept
  {
    return TextInheritedData().TextTransform;
  }

  inline css::computed::TextWrapMode ComputedStyle::TextWrapMode() const noexcept
  {
    return TextInheritedData().TextWrapMode;
  }

  inline css::computed::TextWrapStyle ComputedStyle::TextWrapStyle() const noexcept
  {
    return TextInheritedData().TextWrapStyle;
  }

  inline css::computed::WhiteSpaceCollapse ComputedStyle::WhiteSpaceCollapse() const noexcept
  {
    return TextInheritedData().WhiteSpaceCollapse;
  }

  inline css::computed::WordBreak ComputedStyle::WordBreak() const noexcept
  {
    return TextInheritedData().WordBreak;
  }

  inline css::computed::TextSecurity ComputedStyle::TextSecurity() const noexcept
  {
    return TextInheritedData().TextSecurity;
  }

#pragma endregion

#pragma region TextDecoration

  inline const css::computed::Color &ComputedStyle::TextDecorationColor() const noexcept
  {
    return TextDecorationNonInheritedData().TextDecorationColor;
  }

  inline css::computed::TextDecorationLine ComputedStyle::TextDecorationLine() const noexcept
  {
    return TextDecorationNonInheritedData().TextDecorationLine;
  }

  inline css::computed::TextDecorationSkipInk ComputedStyle::TextDecorationSkipInk() const noexcept
  {
    return TextDecorationInheritedData().TextDecorationSkipInk;
  }

  inline css::computed::TextDecorationStyle ComputedStyle::TextDecorationStyle() const noexcept
  {
    return TextDecorationNonInheritedData().TextDecorationStyle;
  }

  inline const css::computed::TextDecorationThickness &ComputedStyle::TextDecorationThickness() const noexcept
  {
    return TextDecorationNonInheritedData().TextDecorationThickness;
  }

  inline const css::computed::Color &ComputedStyle::TextEmphasisColor() const noexcept
  {
    return TextDecorationInheritedData().TextEmphasisColor;
  }

  inline css::computed::TextEmphasisPosition ComputedStyle::TextEmphasisPosition() const noexcept
  {
    return TextDecorationInheritedData().TextEmphasisPosition;
  }

  inline const css::computed::TextEmphasisStyle &ComputedStyle::TextEmphasisStyle() const noexcept
  {
    return TextDecorationInheritedData().TextEmphasisStyle;
  }

  inline const css::computed::TextShadow &ComputedStyle::TextShadow() const noexcept
  {
    return TextDecorationInheritedData().TextShadow;
  }

  inline const css::computed::TextUnderlineOffset &ComputedStyle::TextUnderlineOffset() const noexcept
  {
    return TextDecorationInheritedData().TextUnderlineOffset;
  }

  inline css::computed::TextUnderlinePosition ComputedStyle::TextUnderlinePosition() const noexcept
  {
    return TextDecorationInheritedData().TextUnderlinePosition;
  }

  inline css::computed::TextDecorationLine ComputedStyle::TextDecorationLineInEffect() const noexcept
  {
    return UsedTextDecorationInheritedData().TextDecorationLineInEffect;
  }

#pragma endregion

#pragma region Transforms

  inline css::computed::BackfaceVisibility ComputedStyle::BackfaceVisibility() const noexcept
  {
    return TransformsNonInheritedData().BackfaceVisibility;
  }

  inline const css::computed::Perspective &ComputedStyle::Perspective() const noexcept
  {
    return TransformsNonInheritedData().Perspective;
  }

  inline const css::computed::PerspectiveOrigin &ComputedStyle::PerspectiveOrigin() const noexcept
  {
    return TransformsNonInheritedData().PerspectiveOrigin;
  }

  inline const css::computed::Rotate &ComputedStyle::Rotate() const noexcept
  {
    return TransformsNonInheritedData().Rotate;
  }

  inline const css::computed::Scale &ComputedStyle::Scale() const noexcept
  {
    return TransformsNonInheritedData().Scale;
  }

  inline const css::computed::Transform &ComputedStyle::Transform() const noexcept
  {
    return TransformsNonInheritedData().Transform;
  }

  inline css::computed::TransformBox ComputedStyle::TransformBox() const noexcept
  {
    return TransformsNonInheritedData().TransformBox;
  }

  inline const css::computed::TransformOrigin &ComputedStyle::TransformOrigin() const noexcept
  {
    return TransformsNonInheritedData().TransformOrigin;
  }

  inline css::computed::TransformStyle ComputedStyle::TransformStyle3D() const noexcept
  {
    return TransformsNonInheritedData().TransformStyle3D;
  }

  inline const css::computed::Translate &ComputedStyle::Translate() const noexcept
  {
    return TransformsNonInheritedData().Translate;
  }

#pragma endregion

#pragma region Transitions

  inline const computed::Transitions &ComputedStyle::Transitions() const noexcept
  {
    return TransitionsNonInheritedData().Transitions;
  }

#pragma endregion

#pragma region UI

  inline css::computed::Appearance ComputedStyle::Appearance() const noexcept
  {
    return UINonInheritedData().Appearance;
  }

  inline const css::computed::AccentColor &ComputedStyle::AccentColor() const noexcept
  {
    return UIInheritedData().AccentColor;
  }

  inline const css::computed::CaretColor &ComputedStyle::CaretColor() const noexcept
  {
    return UIInheritedData().CaretColor;
  }

  inline computed::Cursor ComputedStyle::Cursor() const noexcept
  {
    return UIInheritedData().Cursor;
  }

  inline const css::computed::Color &ComputedStyle::OutlineColor() const noexcept
  {
    return UINonInheritedData().OutlineColor;
  }

  inline css::computed::OutlineStyle ComputedStyle::OutlineStyle() const noexcept
  {
    return UINonInheritedData().OutlineStyle;
  }

  inline css::computed::PointerEvents ComputedStyle::PointerEvents() const noexcept
  {
    return UIInheritedData().PointerEvents;
  }

  inline css::computed::Resize ComputedStyle::Resize() const noexcept
  {
    return UINonInheritedData().Resize;
  }

  inline css::computed::UserSelect ComputedStyle::UserSelect() const noexcept
  {
    return UIInheritedData().UserSelect;
  }

  inline css::computed::UserDrag ComputedStyle::UserDrag() const noexcept
  {
    return UINonInheritedData().UserDrag;
  }

  inline css::computed::UserModify ComputedStyle::UserModify() const noexcept
  {
    return UIInheritedData().UserModify;
  }

  inline computed::CursorType ComputedStyle::GetCursorType() const noexcept
  {
    return UIInheritedData().Cursor.Predefined;
  }

#pragma endregion

#pragma region Viewport

  inline css::computed::Zoom ComputedStyle::Zoom() const noexcept
  {
    return ViewportNonInheritedData().Zoom;
  }

#pragma endregion

#pragma region WillChange

  inline const css::computed::WillChange &ComputedStyle::WillChange() const noexcept
  {
    return WillChangeNonInheritedData().WillChange;
  }

#pragma endregion

#pragma region WritingModes

  inline StyleWritingMode ComputedStyle::ComputedWritingMode() const noexcept
  {
    return GetWritingMode().ComputedWritingMode();
  }

  inline bool ComputedStyle::HasExplicitlySetWritingMode() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetWritingMode;
  }

  inline text::TextDirection ComputedStyle::ComputedDirection() const noexcept
  {
    return GetWritingMode().ComputedTextDirection();
  }

  inline bool ComputedStyle::HasExplicitlySetDirection() const noexcept
  {
    return _nonInheritedData->HasExplicitlySetDirection;
  }

  inline TextOrientation ComputedStyle::ComputedTextOrientation() const noexcept
  {
    return GetWritingMode().ComputedTextOrientation();
  }

  inline css::computed::TextCombineUpright ComputedStyle::TextCombine() const noexcept
  {
    return WritingModesInheritedData().TextCombine;
  }

  inline css::computed::UnicodeBidi ComputedStyle::UnicodeBidi() const noexcept
  {
    return WritingModesNonInheritedData().UnicodeBidi;
  }

#pragma endregion
}
