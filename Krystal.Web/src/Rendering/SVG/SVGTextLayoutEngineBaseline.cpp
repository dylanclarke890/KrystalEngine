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
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInlineText.hpp"
#include "Krystal.Web/Rendering/SVG/SVGTextMetrics.hpp"
#include <cmath>

namespace krys::web
{
  SVGTextLayoutEngineBaseline::SVGTextLayoutEngineBaseline(const FontCascade &font) noexcept : _font(font)
  {
  }

  float SVGTextLayoutEngineBaseline::CalculateBaselineShift(const RenderStyle &style) const noexcept
  {
    return style.BaselineShift().SwitchOn(
      [](const css::keywords::Baseline &) -> float { return 0; },
      [&](const css::keywords::Sub &) -> float { return -_font.MetricsOfPrimaryFont().Height() / 2; },
      [&](const css::keywords::Super &) -> float { return _font.MetricsOfPrimaryFont().Height() / 2; },
      [&](const css::computed::SVGBaselineShift::Length &length) -> float
      { return style::Evaluate<float>(length, _font.Size(), style::ZoomNeeded {}); });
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
      case css::computed::DominantBaseline::UseScript:
        // FIXME: The dominant-baseline and the baseline-table components are set by determining the
        // predominant script of the character data content.
        return css::computed::AlignmentBaseline::Alphabetic;
      case css::computed::DominantBaseline::NoChange:
      case css::computed::DominantBaseline::ResetSize:
        return DominantBaselineToAlignmentBaseline(isVerticalText, *textRenderer.Parent());
      case css::computed::DominantBaseline::Ideographic: return css::computed::AlignmentBaseline::Ideographic;
      case css::computed::DominantBaseline::Alphabetic:  return css::computed::AlignmentBaseline::Alphabetic;
      case css::computed::DominantBaseline::Hanging:     return css::computed::AlignmentBaseline::Hanging;
      case css::computed::DominantBaseline::Mathematical:
        return css::computed::AlignmentBaseline::Mathematical;
      case css::computed::DominantBaseline::Central: return css::computed::AlignmentBaseline::Central;
      case css::computed::DominantBaseline::Middle:  return css::computed::AlignmentBaseline::Middle;
      case css::computed::DominantBaseline::TextAfterEdge:
        return css::computed::AlignmentBaseline::TextAfterEdge;
      case css::computed::DominantBaseline::TextBeforeEdge:
        return css::computed::AlignmentBaseline::TextBeforeEdge;
      default: krys_debug_assert(false); return css::computed::AlignmentBaseline::Baseline;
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
      case css::computed::AlignmentBaseline::BeforeEdge:
      case css::computed::AlignmentBaseline::TextBeforeEdge: return ascent;
      case css::computed::AlignmentBaseline::Middle:         return fontMetrics.XHeight.value_or(0.f) / 2;
      case css::computed::AlignmentBaseline::Central:        return (ascent - descent) / 2;
      case css::computed::AlignmentBaseline::AfterEdge:
      case css::computed::AlignmentBaseline::TextAfterEdge:
      case css::computed::AlignmentBaseline::Ideographic:    return -descent;
      case css::computed::AlignmentBaseline::Alphabetic:     return 0;
      case css::computed::AlignmentBaseline::Hanging:        return ascent * 8 / 10.f;
      case css::computed::AlignmentBaseline::Mathematical:   return ascent / 2;
      case css::computed::AlignmentBaseline::Baseline:       krys_debug_assert(false); return 0;
    }

    krys_debug_assert(false);
    return 0;
  }

  float SVGTextLayoutEngineBaseline::CalculateGlyphOrientationAngle(bool isVerticalText,
                                                                    const RenderStyle &style,
                                                                    char32 character) noexcept
  {
    if (isVerticalText)
    {
      return style::ValueRepresentation<css::computed::SVGGlyphOrientationVertical> {}(
        style.GlyphOrientationVertical(),
        [&](const css::keywords::Auto &)
        {
          // Spec: Fullwidth ideographic and fullwidth Latin text will be set with a glyph-orientation of
          // 0-degrees. Text which is not fullwidth will be set with a glyph-orientation of 90-degrees.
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
          krys_debug_assert(false);
          return 0.0f;
        },
        [](const css::computed::Angle<> &angle) { return static_cast<float>(angle.Value); });
    }

    return style::ValueRepresentation<css::computed::SVGGlyphOrientationHorizontal> {}(
      style.GlyphOrientationHorizontal(),
      [](const css::computed::Angle<> &angle) { return static_cast<float>(angle.Value); });
  }

  namespace
  {
    KRYS_NODISCARD bool GlyphOrientationIsMultiplyOf180Degrees(float orientationAngle) noexcept
    {
      return !(std::fmod(orientationAngle, 180.f));
    }
  }

  float SVGTextLayoutEngineBaseline::CalculateGlyphAdvanceAndOrientation(
    bool isVerticalText, SVGTextMetrics &metrics, float angle, float &xOrientationShift,
    float &yOrientationShift) const noexcept
  {
    bool orientationIsMultiplyOf180Degrees = GlyphOrientationIsMultiplyOf180Degrees(angle);

    // The function is based on spec requirements:
    //
    // Spec: If the 'glyph-orientation-horizontal' results in an orientation angle that is not a multiple of
    // of 180 degrees, then the current text position is incremented according to the vertical metrics of the
    // glyph.
    //
    // Spec: If if the 'glyph-orientation-vertical' results in an orientation angle that is not a multiple of
    // 180 degrees, then the current text position is incremented according to the horizontal metrics of the
    // glyph.

    const FontMetrics &fontMetrics = _font.MetricsOfPrimaryFont();
    float ascent = fontMetrics.Ascent;
    float descent = fontMetrics.Descent;

    // Vertical orientation handling.
    if (isVerticalText)
    {
      float ascentMinusDescent = ascent - descent;
      if (!angle)
      {
        xOrientationShift = (ascentMinusDescent - metrics.Width()) / 2;
        yOrientationShift = ascent;
      }
      else if (angle == 180)
      {
        xOrientationShift = (ascentMinusDescent + metrics.Width()) / 2;
      }
      else if (angle == 270)
      {
        yOrientationShift = metrics.Width();
        xOrientationShift = ascentMinusDescent;
      }

      // Vertical advance calculation.
      if (angle && !orientationIsMultiplyOf180Degrees)
      {
        return metrics.Width();
      }

      return metrics.Height();
    }

    // Horizontal orientation handling.
    if (angle == 90)
    {
      yOrientationShift = -metrics.Width();
    }
    else if (angle == 180)
    {
      xOrientationShift = metrics.Width();
      yOrientationShift = -ascent;
    }
    else if (angle == 270)
    {
      xOrientationShift = metrics.Width();
    }

    // Horizontal advance calculation.
    if (angle && !orientationIsMultiplyOf180Degrees)
    {
      return metrics.Height();
    }

    return metrics.Width();
  }
}
