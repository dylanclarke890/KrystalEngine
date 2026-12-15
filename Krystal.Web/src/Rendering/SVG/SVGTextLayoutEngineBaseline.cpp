/*
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2023 Apple Inc. All rights reserved.
 * Copyright (C) 2014 Google Inc. All rights reserved.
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
 */

#include "Krystal.Web/Rendering/SVG/SVGTextLayoutEngineBaseline.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInlineText.hpp"
#include "Krystal.Web/Rendering/SVG/SVGTextMetrics.hpp"
#include <cmath>

namespace krys::web
{
  SVGTextLayoutEngineBaseline::SVGTextLayoutEngineBaseline(const FontCascade &font) noexcept : _font(font)
  {
  }

  float SVGTextLayoutEngineBaseline::CalculateBaselineShift(const css::ComputedStyle &style) const noexcept
  {
    return style.BaselineShift().SwitchOn(
      [&](const css::keywords::Sub &) -> float { return -_font.MetricsOfPrimaryFont().Height() / 2; },
      [&](const css::keywords::Super &) -> float { return _font.MetricsOfPrimaryFont().Height() / 2; },
      [&](const css::computed::BaselineShift::Length &length) -> float
      { return css::ToUsed<float>(length, _font.Size(), style.UsedZoomForLength()); });
  }

  css::computed::AlignmentBaseline SVGTextLayoutEngineBaseline::DominantBaselineToAlignmentBaseline(
    bool isVerticalText, const RenderElement &textRenderer) const noexcept
  {
    krys_debug_assert(textRenderer.Parent());

    css::computed::DominantBaseline baseline = textRenderer.Style().DominantBaseline();
    if (baseline == css::computed::DominantBaseline::Auto)
    {
      if (isVerticalText)
      {
        baseline = css::computed::DominantBaseline::Central;
      }
      else
      {
        baseline = css::computed::DominantBaseline::Alphabetic;
      }
    }

    switch (baseline)
    {
      case css::computed::DominantBaseline::Ideographic: return css::computed::AlignmentBaseline::Ideographic;
      case css::computed::DominantBaseline::Alphabetic:  return css::computed::AlignmentBaseline::Alphabetic;
      case css::computed::DominantBaseline::Hanging:     return css::computed::AlignmentBaseline::Hanging;
      case css::computed::DominantBaseline::Mathematical:
        return css::computed::AlignmentBaseline::Mathematical;
      case css::computed::DominantBaseline::Central:    return css::computed::AlignmentBaseline::Central;
      case css::computed::DominantBaseline::Middle:     return css::computed::AlignmentBaseline::Middle;
      case css::computed::DominantBaseline::TextBottom: return css::computed::AlignmentBaseline::TextBottom;
      case css::computed::DominantBaseline::TextTop:    return css::computed::AlignmentBaseline::TextTop;
      default:                                          krys_debug_assert(false); return css::computed::AlignmentBaseline::Baseline;
    }
  }

  float SVGTextLayoutEngineBaseline::CalculateAlignmentBaselineShift(
    bool isVerticalText, const RenderSVGInlineText &textRenderer) const noexcept
  {
    auto *textRendererParent = textRenderer.Parent();
    krys_debug_assert(textRendererParent);

    css::computed::AlignmentBaseline baseline = textRenderer.Style().AlignmentBaseline();
    if (baseline == css::computed::AlignmentBaseline::Baseline)
    {
      baseline = DominantBaselineToAlignmentBaseline(isVerticalText, *textRendererParent);
      krys_debug_assert(baseline != css::computed::AlignmentBaseline::Baseline);
    }

    const FontMetrics &fontMetrics = _font.MetricsOfPrimaryFont();
    float ascent = fontMetrics.Ascent;
    float descent = fontMetrics.Descent;

    // Note: http://wiki.apache.org/xmlgraphics-fop/LineLayout/AlignmentHandling
    switch (baseline)
    {
      case css::computed::AlignmentBaseline::TextTop:      return ascent;
      case css::computed::AlignmentBaseline::Middle:       return fontMetrics.XHeight.value_or(0.f) / 2;
      case css::computed::AlignmentBaseline::Central:      return (ascent - descent) / 2;
      case css::computed::AlignmentBaseline::TextBottom:
      case css::computed::AlignmentBaseline::Ideographic:  return -descent;
      case css::computed::AlignmentBaseline::Alphabetic:   return 0;
      case css::computed::AlignmentBaseline::Hanging:      return ascent * 8 / 10.f;
      case css::computed::AlignmentBaseline::Mathematical: return ascent / 2;
      case css::computed::AlignmentBaseline::Baseline:     krys_debug_assert(false); return 0;
    }

    krys_debug_assert(false);
    return 0;
  }

  float SVGTextLayoutEngineBaseline::CalculateGlyphOrientationAngle(bool isVerticalText,
                                                                    const css::ComputedStyle &style,
                                                                    char32 character) noexcept
  {
    if (!isVerticalText)
    {
      return 0.0f;
    }

    switch (style.GetWritingMode().ComputedTextOrientation())
    {
      case TextOrientation::Upright:  return 0.0f;
      case TextOrientation::Sideways: return 90.0f;
      case TextOrientation::Mixed:    break;
    }
    // Full-width text is upright, and the rest is on its side.
    // FIXME: There's not an accurate way to tell if text is fullwidth by looking at a single character.
    switch (text::GetEastAsianWidth(character))
    {
      case text::EastAsianWidth::Neutral:
      case text::EastAsianWidth::Halfwidth:
      case text::EastAsianWidth::Narrow:    return 90.0f;
      case text::EastAsianWidth::Ambiguous:
      case text::EastAsianWidth::Fullwidth:
      case text::EastAsianWidth::Wide:      return 0.0f;
    }
    krys_unreachable();
  }

  float SVGTextLayoutEngineBaseline::CalculateGlyphAdvanceAndOrientation(
    bool isVerticalText, SVGTextMetrics &metrics, float angle, float &xOrientationShift,
    float &yOrientationShift) const noexcept
  {
    if (!isVerticalText)
    {
      return metrics.Width();
    }
    // A glyph on its side advances by its width.
    if (angle)
    {
      return metrics.Width();
    }

    const FontMetrics &fontMetrics = _font.MetricsOfPrimaryFont();
    xOrientationShift = (fontMetrics.Ascent - fontMetrics.Descent - metrics.Width()) / 2;
    yOrientationShift = fontMetrics.Ascent;
    return metrics.Height();
  }
}
