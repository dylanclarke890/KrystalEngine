/*
 * Copyright (C) 2014-2025 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/Painting/InlineTextBoxStyle.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextEdge.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/Infra/TagName.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorInlineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"

namespace krys::web
{
  namespace
  {
    struct UnderlineOffsetArguments
    {
      const css::ComputedStyle &LineStyle;
      Maybe<TextUnderlinePositionUnder> TextUnderlinePositionUnder;
    };

    KRYS_NODISCARD bool IsAncestorAndWithinBlock(const RenderInline &ancestor,
                                                 const RenderObject *child) noexcept
    {
      const RenderObject *object = child;
      while (object && (!object->IsRenderBlock() || object->IsInline()))
      {
        if (object == &ancestor)
        {
          return true;
        }
        object = object->Parent();
      }
      return false;
    }

    KRYS_NODISCARD float
      MinLogicalTopForTextDecorationLineUnder(const inline_iterator::LineBoxIterator &lineBox,
                                              float textRunLogicalTop,
                                              const RenderElement &decoratingBoxRendererForUnderline) noexcept
    {
      auto minLogicalTop = textRunLogicalTop;
      for (auto run = lineBox->LineLeftmostLeafBox(); run; run.TraverseLineRightwardOnLine())
      {
        if (run->Renderer().IsOutOfFlowPositioned())
        {
          continue; // Positioned placeholders don't affect calculations.
        }

        if (!run->Style().TextDecorationLineInEffect().HasUnderline())
        {
          continue; // If the text decoration isn't in effect on the child, then it must be outside of
                    // |decoratingBoxRendererForUnderline|'s hierarchy.
        }

        if (auto *renderInline = DynamicDowncast<RenderInline>(decoratingBoxRendererForUnderline);
            renderInline && !IsAncestorAndWithinBlock(*renderInline, &run->Renderer()))
        {
          continue;
        }

        if (run->IsText()
            || run->Style().TextDecorationSkipInk() == css::computed::TextDecorationSkipInk::None)
        {
          minLogicalTop = std::min<float>(minLogicalTop, run->LogicalTop());
        }
      }
      return minLogicalTop;
    }

    KRYS_NODISCARD float MaxLogicalBottomForTextDecorationLineUnder(
      const inline_iterator::LineBoxIterator &lineBox, float textRunLogicalBottom,
      const RenderElement &decoratingBoxRendererForUnderline) noexcept
    {
      auto maxLogicalBottom = textRunLogicalBottom;
      for (auto run = lineBox->LineLeftmostLeafBox(); run; run.TraverseLineRightwardOnLine())
      {
        if (run->Renderer().IsOutOfFlowPositioned())
        {
          continue; // Positioned placeholders don't affect calculations.
        }

        if (!run->Style().TextDecorationLineInEffect().HasUnderline())
        {
          continue; // If the text decoration isn't in effect on the child, then it must be outside of
                    // |decoratingBoxRendererForUnderline|'s hierarchy.
        }

        if (auto *renderInline = DynamicDowncast<RenderInline>(decoratingBoxRendererForUnderline);
            renderInline && !IsAncestorAndWithinBlock(*renderInline, &run->Renderer()))
        {
          continue;
        }

        if (run->IsText()
            || run->Style().TextDecorationSkipInk() == css::computed::TextDecorationSkipInk::None)
        {
          maxLogicalBottom = std::max<float>(maxLogicalBottom, run->LogicalBottom());
        }
      }
      return maxLogicalBottom;
    }

    KRYS_NODISCARD const RenderElement *
      EnclosingRendererWithTextDecoration(const RenderText &renderer) noexcept
    {
      for (auto *ancestor = renderer.Parent(); ancestor; ancestor = ancestor->Parent())
      {
        if (ancestor->IsRenderBlock())
        {
          return ancestor;
        }

        if (!ancestor->IsRenderInline())
        {
          // We should always find either the block container or an inline box ancestor inbetween.
          return nullptr;
        }

        auto isDecoratingInlineBox = [&]
        {
          auto *element = DynamicDowncast<HTMLElement>(ancestor->GetElement());
          if (element
              && (Is<HTMLAnchorElement>(*element) || element->TagQualifiedName().TagName() == TagName::font))
          {
            // <font> and <a> are always considered decorating boxes.
            return true;
          }
          return ancestor->Style().TextDecorationLine().HasUnderline();
        };
        if (isDecoratingInlineBox())
        {
          return ancestor;
        }
      }

      return nullptr;
    }

    KRYS_NODISCARD float BoxOffsetFromBottomMost(const inline_iterator::LineBoxIterator &lineBox,
                                                 const RenderElement &decoratingInlineBoxRenderer,
                                                 float boxLogicalTop, float boxLogicalBottom) noexcept
    {
      if (decoratingInlineBoxRenderer.GetWritingMode().IsLineInverted())
      {
        return boxLogicalTop
               - MinLogicalTopForTextDecorationLineUnder(lineBox, boxLogicalTop, decoratingInlineBoxRenderer);
      }
      return MaxLogicalBottomForTextDecorationLineUnder(lineBox, boxLogicalBottom,
                                                        decoratingInlineBoxRenderer)
             - boxLogicalBottom;
    }

    KRYS_NODISCARD float TextRunOffsetFromBottomMost(const inline_iterator::LineBoxIterator &lineBox,
                                                     const RenderText &renderer, float textBoxLogicalTop,
                                                     float textBoxLogicalBottom) noexcept
    {
      auto *decoratingBoxRendererForUnderline = EnclosingRendererWithTextDecoration(renderer);
      if (!decoratingBoxRendererForUnderline)
      {
        return 0.f;
      }

      return BoxOffsetFromBottomMost(lineBox, *decoratingBoxRendererForUnderline, textBoxLogicalTop,
                                     textBoxLogicalBottom);
    }

    KRYS_NODISCARD float InlineBoxContentBoxHeight(const inline_iterator::InlineBox &inlineBox) noexcept
    {
      auto contentBoxHeight = inlineBox.LogicalHeight();
      if (!inlineBox.IsRootInlineBox())
      {
        contentBoxHeight -=
          (inlineBox.Renderer().BorderAndPaddingBefore() + inlineBox.Renderer().BorderAndPaddingAfter());
      }
      return contentBoxHeight;
    }

    KRYS_NODISCARD float DefaultGap(const css::ComputedStyle &style) noexcept
    {
      // This represents the gap between the baseline and the closest edge of the underline.
      const float textDecorationBaseFontSize = 16.f;
      return std::max(1.f, std::ceil(style.ComputedFontSize() / textDecorationBaseFontSize / 2.f));
    }

    KRYS_NODISCARD float ComputedUnderlineOffset(const UnderlineOffsetArguments &context) noexcept
    {
      // FIXME: The code for visual overflow detection passes in a null inline text box. This means it is now
      // broken for the case where auto needs to behave like "under".

      // According to the specification `text-underline-position: auto` should avoid drawing through glyphs in
      // scripts where it would not be appropriate (e.g., ideographs).
      // Strictly speaking this can occur whenever the line contains ideographs
      // even if it is horizontal, but detecting this has performance implications. For now we only work with
      // vertical text, since we already determined the baseline type to be ideographic in that case.
      auto &styleToUse = context.LineStyle;
      auto &fontMetrics = styleToUse.MetricsOfPrimaryFont();
      auto underlineOffset = 0.f;
      auto textUnderlinePosition = styleToUse.TextUnderlinePosition();

      if (IsAlignedForUnder(styleToUse))
      {
        krys_debug_assert(context.TextUnderlinePositionUnder);
        // FIXME: This needs to be flipped for sideways-lr.
        if (styleToUse.GetWritingMode().IsVerticalTypographic()
            && textUnderlinePosition.VerticalTypographySide()
                 == css::computed::TextUnderlinePosition::Side::Right)
        {
          // In vertical typographic modes, the underline is aligned as for under, except it is always aligned
          // to the right edge of the text.
          underlineOffset =
            0.f - (styleToUse.TextUnderlineOffset().Resolve(styleToUse) + DefaultGap(styleToUse));
        }
        else
        {
          // Position underline relative to the bottom edge of the lowest element's content box.
          auto desiredOffset =
            context.TextUnderlinePositionUnder->TextRunLogicalHeight
            + std::max(context.TextUnderlinePositionUnder->TextRunOffsetFromBottomMost, 0.f);
          desiredOffset += styleToUse.TextUnderlineOffset().Resolve(styleToUse) + DefaultGap(styleToUse);
          underlineOffset = std::max<float>(desiredOffset, static_cast<float>(fontMetrics.RoundedAscent()));
        }
      }
      else if (textUnderlinePosition.IsFromFont())
      {
        underlineOffset = static_cast<float>(fontMetrics.RoundedAscent())
                          + fontMetrics.UnderlinePosition.value_or(0.f)
                          + styleToUse.TextUnderlineOffset().Resolve(styleToUse);
      }
      else
      {
        underlineOffset = static_cast<float>(fontMetrics.RoundedAscent())
                          + styleToUse.TextUnderlineOffset().Resolve(styleToUse, DefaultGap(styleToUse));
      }
      return underlineOffset;
    }

    KRYS_NODISCARD GlyphOverflow ComputedInkOverflowForDecorations(const css::ComputedStyle &lineStyle,
                                                                   Maybe<float> underlineOffset) noexcept
    {
      // Compensate for the integral ceiling in GraphicsContext::computeLineBoundsAndAntialiasingModeForText()
      if (underlineOffset)
      {
        *underlineOffset += *underlineOffset >= 0 ? 1 : -1;
      }

      auto decoration = lineStyle.TextDecorationLineInEffect();
      if (decoration.IsNone())
      {
        return GlyphOverflow();
      }

      float strokeThickness = lineStyle.TextDecorationThickness().Resolve(lineStyle);
      WavyStrokeParameters wavyStrokeParameters;
      float wavyOffset = 0;

      css::computed::TextDecorationStyle decorationStyle = lineStyle.TextDecorationStyle();
      float height = lineStyle.GetFontCascade().MetricsOfPrimaryFont().Height();
      GlyphOverflow overflowResult;

      if (decorationStyle == css::computed::TextDecorationStyle::Wavy)
      {
        wavyStrokeParameters = GetWavyStrokeParameters(lineStyle.ComputedFontSize());
        wavyOffset = WavyOffsetFromDecoration();
        overflowResult.Left = LayoutUnit(strokeThickness);
        overflowResult.Right = LayoutUnit(strokeThickness);
      }

      // These metrics must match where underlines get drawn.
      // FIXME: Share the code in TextDecorationPainter::paintBackgroundDecorations() so we can just query it
      // for the painted geometry.
      if (decoration.HasUnderline())
      {
        krys_debug_assert(underlineOffset);
        if (decorationStyle == css::computed::TextDecorationStyle::Wavy)
        {
          overflowResult.ExtendBottom(*underlineOffset + wavyOffset
                                      + wavyStrokeParameters.ControlPointDistance + strokeThickness - height);
          overflowResult.ExtendTop(
            -(*underlineOffset + wavyOffset - wavyStrokeParameters.ControlPointDistance - strokeThickness));
        }
        else
        {
          overflowResult.ExtendBottom(*underlineOffset + strokeThickness - height);
          overflowResult.ExtendTop(-*underlineOffset);
        }
      }
      if (decoration.HasOverline())
      {
        RectF rect(PointF(), SizeF(1, strokeThickness));
        float autoTextDecorationThickness =
          css::computed::TextDecorationThickness {css::keywords::Auto {}}.Resolve(lineStyle);
        rect.Move(0, autoTextDecorationThickness - strokeThickness - wavyOffset);
        if (decorationStyle == css::computed::TextDecorationStyle::Wavy)
        {
          FloatBoxExtent wavyExpansion;
          wavyExpansion.SetTop(wavyStrokeParameters.ControlPointDistance);
          wavyExpansion.SetBottom(wavyStrokeParameters.ControlPointDistance);
          Expand(rect, wavyExpansion);
        }
        overflowResult.ExtendTop(-rect.Y());
        overflowResult.ExtendBottom(rect.MaxY() - height);
      }
      if (decoration.HasLineThrough())
      {
        RectF rect(PointF(), SizeF(1, strokeThickness));
        float autoTextDecorationThickness =
          css::computed::TextDecorationThickness {css::keywords::Auto {}}.Resolve(lineStyle);
        auto center = 2 * lineStyle.MetricsOfPrimaryFont().Ascent / 3 + autoTextDecorationThickness / 2;
        rect.Move(0, center - strokeThickness / 2);
        if (decorationStyle == css::computed::TextDecorationStyle::Wavy)
        {
          FloatBoxExtent wavyExpansion;
          wavyExpansion.SetTop(wavyStrokeParameters.ControlPointDistance);
          wavyExpansion.SetBottom(wavyStrokeParameters.ControlPointDistance);
          Expand(rect, wavyExpansion);
        }
        overflowResult.ExtendTop(-rect.Y());
        overflowResult.ExtendBottom(rect.MaxY() - height);
      }
      return overflowResult;
    }
  }

  WavyStrokeParameters GetWavyStrokeParameters(float fontSize) noexcept
  {
    WavyStrokeParameters result;
    // More information is in the WavyStrokeParameters definition.
    result.ControlPointDistance = static_cast<float>(fontSize * 1.5 / 16);
    result.Step = static_cast<float>(fontSize / 4.5);
    return result;
  }

  bool IsAlignedForUnder(const css::ComputedStyle &decoratingBoxStyle) noexcept
  {
    auto underlinePosition = decoratingBoxStyle.TextUnderlinePosition();
    if (underlinePosition.IsUnder())
    {
      return true;
    }
    if (!decoratingBoxStyle.GetWritingMode().IsVerticalTypographic()
        || decoratingBoxStyle.GetWritingMode().IsSidewaysOrientation())
    {
      return false;
    }

    switch (underlinePosition.VerticalTypographySide())
    {
      case css::computed::TextUnderlinePosition::Side::Left:
      case css::computed::TextUnderlinePosition::Side::Right:
        // In vertical typographic modes, the underline is aligned as for under for 'left' and 'right'.
        return true;
      case css::computed::TextUnderlinePosition::Side::NoPreference:
        // When left/right support is not enabled.
        // FIXME: The offset check is mostly about visual overflow, consider splitting out.
        return underlinePosition.IsAuto() && decoratingBoxStyle.TextUnderlineOffset().IsAuto();
    }
    krys_unreachable();
  }

  GlyphOverflow InkOverflowForDecorations(const css::ComputedStyle &style,
                                          TextUnderlinePositionUnder textUnderlinePositionUnder) noexcept
  {
    auto underlineOffset = style.TextDecorationLineInEffect().HasUnderline()
                             ? Maybe<float>(ComputedUnderlineOffset({style, textUnderlinePositionUnder}))
                             : null;
    return ComputedInkOverflowForDecorations(style, underlineOffset);
  }

  GlyphOverflow InkOverflowForDecorations(const inline_iterator::LineBoxIterator &lineBox,
                                          const RenderText &renderer, float textBoxLogicalTop,
                                          float textBoxLogicalBottom) noexcept
  {
    auto &style = lineBox->IsFirst() ? renderer.FirstLineStyle() : renderer.Style();
    auto textUnderlinePositionUnder = Maybe<TextUnderlinePositionUnder> {};

    if (IsAlignedForUnder(style))
    {
      auto textRunOffset =
        TextRunOffsetFromBottomMost(lineBox, renderer, textBoxLogicalTop, textBoxLogicalBottom);
      textUnderlinePositionUnder =
        TextUnderlinePositionUnder {textBoxLogicalBottom - textBoxLogicalTop, textRunOffset};
    }

    auto underlineOffset = style.TextDecorationLineInEffect().HasUnderline()
                             ? Maybe<float>(ComputedUnderlineOffset({style, textUnderlinePositionUnder}))
                             : null;
    return ComputedInkOverflowForDecorations(style, underlineOffset);
  }

  GlyphOverflow InkOverflowForDecorations(const css::ComputedStyle &style) noexcept
  {
    auto underlineOffset = style.TextDecorationLineInEffect().HasUnderline()
                             ? Maybe<float>(ComputedUnderlineOffset({style, {}}))
                             : null;
    return ComputedInkOverflowForDecorations(style, underlineOffset);
  }

  float TextBoxEdgeAdjustmentForUnderline(const css::ComputedStyle &style) noexcept
  {
    if (!style.GetWritingMode().IsHorizontal())
    {
      // FIXME: In TextBoxPainter, we need to figure out how logical coords work in vertical writing mode
      // (when context is rotated).
      return 0.f;
    }

    if (style.TextBoxTrim() != css::computed::TextBoxTrim::TrimStart
        && style.TextBoxTrim() != css::computed::TextBoxTrim::TrimBoth)
    {
      return 0.f;
    }

    auto textEdge = style.TextBoxEdge().TryTextEdgePair();
    if (!textEdge)
    {
      return 0.f;
    }

    auto &fontMetrics = style.MetricsOfPrimaryFont();
    switch (textEdge->Over)
    {
      case css::computed::TextEdgeOver::Text: return 0.f;
      case css::computed::TextEdgeOver::Cap:
        return static_cast<float>(fontMetrics.RoundedAscent() - fontMetrics.RoundedCapHeight());
      case css::computed::TextEdgeOver::Ex: return std::round(fontMetrics.XHeight.value_or(0.f));
      case css::computed::TextEdgeOver::Ideographic:
        return static_cast<float>(fontMetrics.RoundedAscent(FontBaseline::Ideographic));
      case css::computed::TextEdgeOver::IdeographicInk:
        // FIXME: Not implemented yet.
        return 0.f;
    }
    krys_debug_assert(false);
    return 0.f;
  }

  float UnderlineOffsetForTextBoxPainting(const inline_iterator::InlineBox &inlineBox,
                                          const css::ComputedStyle &style) noexcept
  {
    if (!IsAlignedForUnder(style))
    {
      return UnderlineOffsetForDecoratingBox(style, 0.f, 0.f, inlineBox.IsRootInlineBox());
    }
    auto textRunOffset = BoxOffsetFromBottomMost(inlineBox.GetLineBox(), inlineBox.Renderer(),
                                                 inlineBox.LogicalTop(), inlineBox.LogicalBottom());
    return UnderlineOffsetForDecoratingBox(style, InlineBoxContentBoxHeight(inlineBox), textRunOffset,
                                           inlineBox.IsRootInlineBox());
  }

  float UnderlineOffsetForDecoratingBox(const css::ComputedStyle &style, float contentBoxHeight,
                                        float offsetFromBottomMost, bool isRootInlineBox) noexcept
  {
    auto underlineOffset = IsAlignedForUnder(style)
                             ? ComputedUnderlineOffset(
                                 {style, TextUnderlinePositionUnder {contentBoxHeight, offsetFromBottomMost}})
                             : ComputedUnderlineOffset({style, {}});
    return underlineOffset - (!isRootInlineBox ? TextBoxEdgeAdjustmentForUnderline(style) : 0.f);
  }

  float OverlineOffsetForTextBoxPainting(const inline_iterator::InlineBox &inlineBox,
                                         const css::ComputedStyle &style) noexcept
  {
    if (!style.GetWritingMode().IsVerticalTypographic())
    {
      return {};
    }
    return OverlineOffsetForDecoratingBox(style, InlineBoxContentBoxHeight(inlineBox));
  }

  float OverlineOffsetForDecoratingBox(const css::ComputedStyle &style, float contentBoxHeight) noexcept
  {
    if (!style.GetWritingMode().IsVerticalTypographic())
    {
      return {};
    }

    // If 'right' causes the underline to be drawn on the "over" side of the text, then an overline also
    // switches sides and is drawn on the "under" side.
    auto underlinePosition = style.TextUnderlinePosition();
    return underlinePosition.VerticalTypographySide() == css::computed::TextUnderlinePosition::Side::Right
             ? contentBoxHeight + DefaultGap(style)
             : (0.f - DefaultGap(style));
  }
}
