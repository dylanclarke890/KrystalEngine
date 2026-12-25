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

#include "Krystal.Web/Rendering/Painting/InlineBoxDecorations.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorInlineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Painting/Text/InlineTextBoxStyle.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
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

  float OverlineOffsetForTextBoxPainting(const inline_iterator::InlineBox &inlineBox,
                                         const css::ComputedStyle &style) noexcept
  {
    if (!style.GetWritingMode().IsVerticalTypographic())
    {
      return {};
    }
    return OverlineOffsetForDecoratingBox(style, InlineBoxContentBoxHeight(inlineBox));
  }
}
