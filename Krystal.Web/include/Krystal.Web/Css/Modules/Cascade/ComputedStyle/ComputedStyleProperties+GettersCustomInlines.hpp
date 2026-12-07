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

#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyleProperties.hpp"

#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Animation/WebAnimationTypes.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/FillLayers.hpp"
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
#include "Krystal.Web/Css/Modules/Text/Computed/ContentLanguage.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/Appearance.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeDescription.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Rendering/Style/StyleBackdropFilterData.hpp"
#include "Krystal.Web/Rendering/Style/StyleBackgroundData.hpp"
#include "Krystal.Web/Rendering/Style/StyleBoxData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFilterData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFlexibleBoxData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFontData.hpp"
#include "Krystal.Web/Rendering/Style/StyleGridData.hpp"
#include "Krystal.Web/Rendering/Style/StyleGridItemData.hpp"
#include "Krystal.Web/Rendering/Style/StyleInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMiscNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMultiColData.hpp"
#include "Krystal.Web/Rendering/Style/StyleNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleRareInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleRareNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleSurroundData.hpp"
#include "Krystal.Web/Rendering/Style/StyleTransformData.hpp"
#include "Krystal.Web/Rendering/Style/SVGRenderStyle.hpp"
#include "Krystal.Web/Text/UnicodeBidi.hpp"

namespace krys::web::style
{
  // FIXME: Support generating properties that have their storage spread out

  inline css::computed::Cursor ComputedStyleProperties::Cursor() const noexcept
  {
    return {_rareInheritedData->CursorImages,
            static_cast<css::computed::CursorType>(_inheritedFlags.CursorType)};
  }

  inline css::computed::ZIndex ComputedStyleProperties::SpecifiedZIndex() const noexcept
  {
    return _nonInheritedData->BoxData->SpecifiedZIndex();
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

  inline css::computed::LineWidth ComputedStyleProperties::BorderBottomWidth() const noexcept
  {
    return Border().BorderBottomWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderLeftWidth() const noexcept
  {
    return Border().BorderLeftWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderRightWidth() const noexcept
  {
    return Border().BorderRightWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::BorderTopWidth() const noexcept
  {
    return Border().BorderTopWidth();
  }

  inline css::computed::LineWidth ComputedStyleProperties::ColumnRuleWidth() const noexcept
  {
    return _nonInheritedData->MiscData->MultiCol->ColumnRuleWidth();
  }

  // FIXME: Support font properties.

  inline float ComputedStyleProperties::SpecifiedFontSize() const noexcept
  {
    return GetFontDescription().SpecifiedSize;
  }

  inline css::computed::FontFamilies ComputedStyleProperties::FontFamily() const noexcept
  {
    return {List<CSSOMStringAtom> {GetFontDescription().Families}, GetFontDescription().IsSpecifiedFont};
  }

  inline css::computed::FontPalette ComputedStyleProperties::FontPalette() const noexcept
  {
    return GetFontDescription().Palette;
  }

  inline css::computed::FontSizeAdjust ComputedStyleProperties::FontSizeAdjust() const noexcept
  {
    return GetFontDescription().SizeAdjust;
  }

  inline css::computed::FontStyle ComputedStyleProperties::FontStyle() const noexcept
  {
    return {GetFontDescription().Selection.Slope, GetFontDescription().StyleAxis};
  }

  inline FontOpticalSizing ComputedStyleProperties::FontOpticalSizing() const noexcept
  {
    return GetFontDescription().OpticalSizing;
  }

  inline css::computed::FontFeatureSettings ComputedStyleProperties::FontFeatureSettings() const noexcept
  {
    return GetFontDescription().FeatureSettings;
  }

  inline css::computed::FontVariationSettings ComputedStyleProperties::FontVariationSettings() const noexcept
  {
    return GetFontDescription().VariationSettings;
  }

  inline css::computed::FontWeight ComputedStyleProperties::FontWeight() const noexcept
  {
    return GetFontDescription().Selection.Weight;
  }

  inline css::computed::FontWidth ComputedStyleProperties::FontWidth() const noexcept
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

  inline css::computed::FontVariantAlternates ComputedStyleProperties::FontVariantAlternates() const noexcept
  {
    return GetFontDescription().Variants.Alternates;
  }

  inline FontVariantCaps ComputedStyleProperties::FontVariantCaps() const noexcept
  {
    return GetFontDescription().Variants.Caps;
  }

  inline css::computed::FontVariantEastAsian ComputedStyleProperties::FontVariantEastAsian() const noexcept
  {
    return GetFontDescription().Variants.EastAsian();
  }

  inline FontVariantEmoji ComputedStyleProperties::FontVariantEmoji() const noexcept
  {
    return GetFontDescription().Variants.Emoji;
  }

  inline css::computed::FontVariantLigatures ComputedStyleProperties::FontVariantLigatures() const noexcept
  {
    return GetFontDescription().Variants.Ligatures();
  }

  inline css::computed::FontVariantNumeric ComputedStyleProperties::FontVariantNumeric() const noexcept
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

  inline css::computed::TextAutospace ComputedStyleProperties::TextAutospace() const noexcept
  {
    return GetFontDescription().Autospace;
  }

  inline css::computed::TextSpacingTrim ComputedStyleProperties::TextSpacingTrim() const noexcept
  {
    return GetFontDescription().SpacingTrim;
  }

  inline css::computed::ContentLanguage ComputedStyleProperties::Locale() const noexcept
  {
    return GetFontDescription().Locale.Specified();
  }
}
