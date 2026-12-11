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

#include "Krystal.Web/Css/ScrollSnap/Computed/ScrollPadding.hpp"

#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web::css
{
  LayoutUnit Evaluation<computed::ScrollPaddingEdge, LayoutUnit>::operator()(
    const computed::ScrollPaddingEdge &edge, LayoutUnit referenceLength, ZoomFactor token) noexcept
  {
    return krys::SwitchOn(
      edge,
      [&](const computed::ScrollPaddingEdge::Fixed &fixed) { return Evaluate<LayoutUnit>(fixed, token); },
      [&](const computed::ScrollPaddingEdge::Percentage &percentage)
      { return Evaluate<LayoutUnit>(percentage, referenceLength); },
      [&](const computed::ScrollPaddingEdge::Calc &calculated)
      { return Evaluate<LayoutUnit>(calculated, referenceLength, token); },
      [&](const keywords::Auto &) { return 0_lu; });
  }

  float Evaluation<computed::ScrollPaddingEdge, float>::operator()(const computed::ScrollPaddingEdge &edge,
                                                                   float referenceLength,
                                                                   ZoomFactor token) noexcept
  {
    return krys::SwitchOn(
      edge, [&](const computed::ScrollPaddingEdge::Fixed &fixed) { return Evaluate<float>(fixed, token); },
      [&](const computed::ScrollPaddingEdge::Percentage &percentage)
      { return Evaluate<float>(percentage, referenceLength); },
      [&](const computed::ScrollPaddingEdge::Calc &calculated)
      { return Evaluate<float>(calculated, referenceLength, token); },
      [&](const keywords::Auto &) { return 0.0f; });
  }

  KRYS_NODISCARD LayoutBoxExtent ExtentForRect(const computed::ScrollPaddingBox &padding,
                                               const LayoutRect &rect, ZoomFactor token) noexcept
  {
    return LayoutBoxExtent {
      Evaluate<LayoutUnit>(padding->Top(), rect.Height(), token),
      Evaluate<LayoutUnit>(padding->Right(), rect.Width(), token),
      Evaluate<LayoutUnit>(padding->Bottom(), rect.Height(), token),
      Evaluate<LayoutUnit>(padding->Left(), rect.Width(), token),
    };
  }
}
