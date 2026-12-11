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
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBackgroundData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleBoxData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleMultiColData.hpp"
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
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Rendering/Style/StyleBackdropFilterData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFilterData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFlexibleBoxData.hpp"
#include "Krystal.Web/Rendering/Style/StyleFontData.hpp"
#include "Krystal.Web/Rendering/Style/StyleGridData.hpp"
#include "Krystal.Web/Rendering/Style/StyleGridItemData.hpp"
#include "Krystal.Web/Rendering/Style/StyleMiscNonInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/StyleNonInheritedData.hpp"

namespace krys::web::css
{
  inline Colour ComputedStyleProperties::InitialColor() noexcept
  {
    return Colour::black;
  }

  constexpr computed::LineWidth ComputedStyleProperties::InitialBorderBottomWidth() noexcept
  {
    return computed::LineWidth {3.0f};
  }

  constexpr computed::LineWidth ComputedStyleProperties::InitialBorderLeftWidth() noexcept
  {
    return computed::LineWidth {3.0f};
  }

  constexpr computed::LineWidth ComputedStyleProperties::InitialBorderRightWidth() noexcept
  {
    return computed::LineWidth {3.0f};
  }

  constexpr computed::LineWidth ComputedStyleProperties::InitialBorderTopWidth() noexcept
  {
    return computed::LineWidth {3.0f};
  }

  constexpr computed::LineWidth ComputedStyleProperties::InitialColumnRuleWidth() noexcept
  {
    return computed::LineWidth {3.0f};
  }

  constexpr computed::LineWidth ComputedStyleProperties::InitialOutlineWidth() noexcept
  {
    return computed::LineWidth {3.0f};
  }

  constexpr computed::TextEmphasisPosition ComputedStyleProperties::InitialTextEmphasisPosition() noexcept
  {
    return {computed::TextEmphasisPositionValue::Over, computed::TextEmphasisPositionValue::Right};
  }

  constexpr computed::PositionVisibility ComputedStyleProperties::InitialPositionVisibility() noexcept
  {
    return computed::PositionVisibilityValue::AnchorsVisible;
  }
}
