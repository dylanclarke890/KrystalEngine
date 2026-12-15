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

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties.hpp"

#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Animation/WebAnimationTypes.hpp"
#include "Krystal.Web/Css/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/Css/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBackdropFilterData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBackgroundData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBoxData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleFilterData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleFlexibleBoxData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleFontData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleGridData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleGridItemData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleMiscNonInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleMultiColData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleNonInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleRareInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleRareNonInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleSurroundData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleTransformData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/SVGRenderStyle.hpp"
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
#include "Krystal.Web/Css/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/Css/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/Css/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/Css/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/Css/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Css/UI/Computed/Appearance.hpp"
#include "Krystal.Web/Css/WritingModes/Computed/UnicodeBidi.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeDescription.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css
{
  // FIXME: Support generating properties that have their storage spread out

  inline computed::Cursor ComputedStyleProperties::Cursor() const noexcept
  {
    return {_rareInheritedData->CursorImages, static_cast<computed::CursorType>(_inheritedFlags.CursorType)};
  }

  // FIXME: Support writing mode properties.

  inline text::TextDirection ComputedStyleProperties::ComputedDirection() const noexcept
  {
    return GetWritingMode().ComputedTextDirection();
  }

  inline StyleWritingMode ComputedStyleProperties::ComputedWritingMode() const noexcept
  {
    return GetWritingMode().ComputedWritingMode();
  }

  inline TextOrientation ComputedStyleProperties::ComputedTextOrientation() const noexcept
  {
    return GetWritingMode().ComputedTextOrientation();
  }

  // FIXME: Support properties where the getter returns a different value than the setter checks for equality
  // or rename these to be used*() and generate the real getters.

  inline computed::LineWidth ComputedStyleProperties::BorderBottomWidth() const noexcept
  {
    return BorderBottom().ComputedWidth();
  }

  inline computed::LineWidth ComputedStyleProperties::BorderLeftWidth() const noexcept
  {
    return BorderLeft().ComputedWidth();
  }

  inline computed::LineWidth ComputedStyleProperties::BorderRightWidth() const noexcept
  {
    return BorderRight().ComputedWidth();
  }

  inline computed::LineWidth ComputedStyleProperties::BorderTopWidth() const noexcept
  {
    return BorderTop().ComputedWidth();
  }

  inline computed::LineWidth ComputedStyleProperties::ColumnRuleWidth() const noexcept
  {
    // Computed value: 0 if `column-rule-style` is `none` or `hidden`.
    // @see https://drafts.csswg.org/css-multicol-1/#crw
    if (ColumnRuleStyle() <= computed::BorderStyle::Hidden)
    {
      return computed::LineWidth {0_css_px};
    }
    return _nonInheritedData->MiscData->MultiCol->ColumnRule.Width;
  }

  // FIXME: Support font properties.

  inline float ComputedStyleProperties::SpecifiedFontSize() const noexcept
  {
    return GetFontDescription().SpecifiedSize;
  }

  inline computed::FontFamily ComputedStyleProperties::FontFamily() const noexcept
  {
    return {List<CSSOMStringAtom> {GetFontDescription().Families}, GetFontDescription().IsSpecifiedFont};
  }

  inline computed::FontPalette ComputedStyleProperties::FontPalette() const noexcept
  {
    return GetFontDescription().Palette;
  }

  inline computed::FontSizeAdjust ComputedStyleProperties::FontSizeAdjust() const noexcept
  {
    return GetFontDescription().SizeAdjust;
  }

  inline computed::FontStyle ComputedStyleProperties::FontStyle() const noexcept
  {
    return {GetFontDescription().Selection.Slope, GetFontDescription().StyleAxis};
  }

  inline FontOpticalSizing ComputedStyleProperties::FontOpticalSizing() const noexcept
  {
    return GetFontDescription().OpticalSizing;
  }

  inline computed::FontFeatureSettings ComputedStyleProperties::FontFeatureSettings() const noexcept
  {
    return GetFontDescription().FeatureSettings;
  }

  inline computed::FontVariationSettings ComputedStyleProperties::FontVariationSettings() const noexcept
  {
    return GetFontDescription().VariationSettings;
  }

  inline computed::FontWeight ComputedStyleProperties::FontWeight() const noexcept
  {
    return GetFontDescription().Selection.Weight;
  }

  inline computed::FontWidth ComputedStyleProperties::FontWidth() const noexcept
  {
    return GetFontDescription().Selection.Width;
  }

  inline Kerning ComputedStyleProperties::FontKerning() const noexcept
  {
    return GetFontDescription().FontKerning;
  }

  inline FontSynthesisLonghandValue ComputedStyleProperties::FontSynthesisSmallCaps() const noexcept
  {
    return GetFontDescription().Synthesis.SmallCaps;
  }

  inline FontSynthesisLonghandValue ComputedStyleProperties::FontSynthesisStyle() const noexcept
  {
    return GetFontDescription().Synthesis.Style;
  }

  inline FontSynthesisLonghandValue ComputedStyleProperties::FontSynthesisWeight() const noexcept
  {
    return GetFontDescription().Synthesis.Weight;
  }

  inline computed::FontVariantAlternates ComputedStyleProperties::FontVariantAlternates() const noexcept
  {
    return GetFontDescription().Variants.Alternates;
  }

  inline FontVariantCaps ComputedStyleProperties::FontVariantCaps() const noexcept
  {
    return GetFontDescription().Variants.Caps;
  }

  inline computed::FontVariantEastAsian ComputedStyleProperties::FontVariantEastAsian() const noexcept
  {
    return GetFontDescription().Variants.EastAsian();
  }

  inline FontVariantEmoji ComputedStyleProperties::FontVariantEmoji() const noexcept
  {
    return GetFontDescription().Variants.Emoji;
  }

  inline computed::FontVariantLigatures ComputedStyleProperties::FontVariantLigatures() const noexcept
  {
    return GetFontDescription().Variants.Ligatures();
  }

  inline computed::FontVariantNumeric ComputedStyleProperties::FontVariantNumeric() const noexcept
  {
    return GetFontDescription().Variants.Numeric();
  }

  inline FontVariantPosition ComputedStyleProperties::FontVariantPosition() const noexcept
  {
    return GetFontDescription().Variants.Position;
  }

  inline TextRenderingMode ComputedStyleProperties::TextRendering() const noexcept
  {
    return GetFontDescription().RenderingMode;
  }

  inline computed::TextAutospace ComputedStyleProperties::TextAutospace() const noexcept
  {
    return GetFontDescription().Autospace;
  }

  inline computed::TextSpacingTrim ComputedStyleProperties::TextSpacingTrim() const noexcept
  {
    return GetFontDescription().SpacingTrim;
  }

  inline computed::ContentLanguage ComputedStyleProperties::Locale() const noexcept
  {
    return GetFontDescription().Locale.Specified();
  }
}
