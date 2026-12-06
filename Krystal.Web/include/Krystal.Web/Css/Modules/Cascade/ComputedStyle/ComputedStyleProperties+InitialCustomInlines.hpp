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
#include "Krystal.Web/Css/Modules/Text/Computed/TextAlign.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextAutospace.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextSpacingTrim.hpp"
#include "Krystal.Web/Css/Modules/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Modules/UI/Computed/Appearance.hpp"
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
#include "Krystal.Web/Style/Values/NonStandard/WebKitLocale.hpp"
#include "Krystal.Web/Text/UnicodeBidi.hpp"

namespace krys::web::style
{
  constexpr css::computed::SVGGlyphOrientationHorizontal
    ComputedStyleProperties::InitialGlyphOrientationHorizontal() noexcept
  {
    return css::computed::SVGGlyphOrientationHorizontal::Degrees0;
  }

  inline Colour ComputedStyleProperties::InitialColor() noexcept
  {
    return Colour::black;
  }

  constexpr css::computed::LineWidth ComputedStyleProperties::InitialBorderBottomWidth() noexcept
  {
    return css::computed::LineWidth {3.0f};
  }

  constexpr css::computed::LineWidth ComputedStyleProperties::InitialBorderLeftWidth() noexcept
  {
    return css::computed::LineWidth {3.0f};
  }

  constexpr css::computed::LineWidth ComputedStyleProperties::InitialBorderRightWidth() noexcept
  {
    return css::computed::LineWidth {3.0f};
  }

  constexpr css::computed::LineWidth ComputedStyleProperties::InitialBorderTopWidth() noexcept
  {
    return css::computed::LineWidth {3.0f};
  }

  constexpr css::computed::LineWidth ComputedStyleProperties::InitialColumnRuleWidth() noexcept
  {
    return css::computed::LineWidth {3.0f};
  }

  constexpr css::computed::LineWidth ComputedStyleProperties::InitialOutlineWidth() noexcept
  {
    return css::computed::LineWidth {3.0f};
  }

  constexpr WebkitLineBoxContain ComputedStyleProperties::InitialLineBoxContain() noexcept
  {
    return {WebkitLineBoxContainValue::Block, WebkitLineBoxContainValue::Inline,
            WebkitLineBoxContainValue::Replaced};
  }

  constexpr css::computed::TextEmphasisPosition
    ComputedStyleProperties::InitialTextEmphasisPosition() noexcept
  {
    return {css::computed::TextEmphasisPositionValue::Over, css::computed::TextEmphasisPositionValue::Right};
  }

  constexpr css::computed::PositionVisibility ComputedStyleProperties::InitialPositionVisibility() noexcept
  {
    return css::computed::PositionVisibilityValue::AnchorsVisible;
  }
}
