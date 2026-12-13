/*
 * Copyright (C) 2020 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Align/Used/SelfAlignment.hpp"

#include "Krystal.Web/Css/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css::used
{
  bool LeftOrRightIsStart(bool left, LogicalBoxAxis axis, WritingMode writingMode) noexcept
  {
    if (LogicalBoxAxis::Inline == axis)
    {
      return writingMode.IsLogicalLeftInlineStart() == left;
    }
    if (writingMode.IsVertical())
    {
      return writingMode.IsBlockLeftToRight() == left;
    }
    return true;
  }

  SelfPosition PositionInContext(KeywordId keyword, const SelfAlignmentContext &context) noexcept
  {
    const auto &container = context.ContainerWritingMode;
    const auto &subject = context.SubjectWritingMode;
    auto inInline = LogicalBoxAxis::Inline == context.ContainerAxis;
    auto startOrEnd = [](bool start)
    {
      return start ? SelfPosition::Start : SelfPosition::End;
    };
    switch (keyword)
    {
      case KeywordId::FlowStart:
      case KeywordId::FlowEnd:   return startOrEnd((keyword == KeywordId::FlowStart) != context.FlowReversed);
      case KeywordId::SelfStart:
      case KeywordId::SelfEnd:
      {
        auto matches =
          inInline ? container.IsInlineMatchingAny(subject) : container.IsBlockMatchingAny(subject);
        return startOrEnd(matches == (keyword == KeywordId::SelfStart));
      }
      case KeywordId::Left:
      case KeywordId::Right:
        return startOrEnd(LeftOrRightIsStart(keyword == KeywordId::Left, context.ContainerAxis, container));
      default: return *FromKeywordId<SelfPosition>(keyword);
    }
  }

  LayoutUnit SelfAlignment::AdjustmentFromStartEdge(LayoutUnit extraSpace, SelfPosition alignmentPosition,
                                                    LogicalBoxAxis containerAxis,
                                                    WritingMode containerWritingMode,
                                                    WritingMode selfWritingMode) noexcept
  {
    switch (alignmentPosition)
    {
      case SelfPosition::Normal:
      case SelfPosition::Stretch:
      case SelfPosition::Start:        return 0_lu;

      case SelfPosition::Center:
      case SelfPosition::AnchorCenter: return extraSpace / 2;

      case SelfPosition::End:          return extraSpace;

      case SelfPosition::Baseline:
        // Self-start if self block axis; else fall back to start.
        if (!selfWritingMode.IsOrthogonal(containerWritingMode))
        {
          if (LogicalBoxAxis::Inline == containerAxis)
          {
            return 0_lu;
          }
          return containerWritingMode.IsBlockOpposing(selfWritingMode) ? extraSpace : 0_lu;
        }
        if (LogicalBoxAxis::Inline == containerAxis) // Self block axis.
        {
          return containerWritingMode.IsInlineMatchingAny(selfWritingMode) ? 0_lu : extraSpace;
        }
        return 0_lu;

      case SelfPosition::LastBaseline:
        // Self-end if self block axis; else fall back to end.
        if (!selfWritingMode.IsOrthogonal(containerWritingMode))
        {
          if (LogicalBoxAxis::Inline == containerAxis)
          {
            return extraSpace;
          }
          return containerWritingMode.IsBlockOpposing(selfWritingMode) ? 0_lu : extraSpace;
        }
        if (LogicalBoxAxis::Inline == containerAxis) // Self block axis.
        {
          return containerWritingMode.IsInlineMatchingAny(selfWritingMode) ? extraSpace : 0_lu;
        }
        return extraSpace;

      default: krys_debug_assert_msg(false, "Unreachable"); return 0_lu;
    }
  }
}
