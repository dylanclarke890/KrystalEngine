/*
 * Copyright (C) 2018 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Layout/Floats/FloatAvoider.hpp"
#include <algorithm>

namespace krys::web::layout
{
  // Floating boxes intersect their margin box with the other floats in the context,
  // while other float avoiders (e.g. non-floating formatting context roots) intersect their border box.
  FloatAvoider::FloatAvoider(LayoutPoint absoluteTopLeft, LayoutUnit borderBoxWidth,
                             const BoxGeometry::Edges &margin,
                             BoxGeometry::HorizontalEdges containingBlockAbsoluteContentBox,
                             bool isFloatingPositioned, bool isStartAligned) noexcept
      : _absoluteTopLeft(absoluteTopLeft), _borderBoxWidth(borderBoxWidth), _margin(margin),
        _containingBlockAbsoluteContentBox(containingBlockAbsoluteContentBox),
        _isFloatingPositioned(isFloatingPositioned), _isStartAligned(isStartAligned)
  {
    _absoluteTopLeft.SetX(InitialInlineStart());
  }

  void FloatAvoider::SetInlineStart(LayoutUnit inlineStart) noexcept
  {
    if (IsStartAligned() && IsFloatingBox())
    {
      inlineStart += MarginStart();
    }

    if (!IsStartAligned())
    {
      inlineStart -= BorderBoxWidth();
      if (IsFloatingBox())
      {
        inlineStart -= MarginEnd();
      }
    }

    auto constrainedByContainingBlock = [&]
    {
      // Horizontal position is constrained by the containing block's content box.
      // Compute the horizontal position for the new floating by taking both the contining block and the
      // current left/right floats into account.
      if (IsStartAligned())
      {
        return std::max(_containingBlockAbsoluteContentBox.Start + MarginStart(), inlineStart);
      }

      // Make sure it does not overflow the containing block on the right.
      return std::min(inlineStart, _containingBlockAbsoluteContentBox.End - MarginBoxWidth() + MarginStart());
    }();

    _absoluteTopLeft.SetX(constrainedByContainingBlock);
  }

  void FloatAvoider::SetBlockStart(LayoutUnit blockStart) noexcept
  {
    if (IsFloatingBox())
    {
      blockStart += MarginBefore();
    }

    _absoluteTopLeft.SetY(blockStart);
  }

  LayoutUnit FloatAvoider::InitialInlineStart() const noexcept
  {
    if (IsStartAligned())
    {
      return _containingBlockAbsoluteContentBox.Start + MarginStart();
    }
    return _containingBlockAbsoluteContentBox.End - MarginEnd() - BorderBoxWidth();
  }

  bool FloatAvoider::OverflowsContainingBlock() const noexcept
  {
    // At its containing block's edge it's as wide as it is: only what other floats push away from there
    // mustn't stick out.
    // @see https://www.w3.org/TR/CSS2/visuren.html#float-rules
    if (IsFloatingBox() && _absoluteTopLeft.X() == InitialInlineStart())
    {
      return false;
    }

    auto left = _absoluteTopLeft.X() - MarginStart();
    if (_containingBlockAbsoluteContentBox.Start > left)
    {
      return true;
    }

    auto right = left + MarginBoxWidth();
    return _containingBlockAbsoluteContentBox.End < right;
  }
}
