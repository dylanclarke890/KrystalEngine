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

#include "Krystal.Web/Css/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/Css/Align/Used/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Used/ContentPosition.hpp"
#include "Krystal.Web/Css/Align/Used/Internals/LeftOrRightIsStart.hpp"

namespace krys::web::css::used
{
  ContentPosition PositionInContext(KeywordId keyword, const ContentAlignmentContext &context) noexcept
  {
    auto startOrEnd = [](bool start)
    {
      return start ? ContentPosition::Start : ContentPosition::End;
    };
    switch (keyword)
    {
      case KeywordId::FlowStart:
      case KeywordId::FlowEnd:
      case KeywordId::FlexStart:
      case KeywordId::FlexEnd:
      {
        auto flowStart = keyword == KeywordId::FlowStart || keyword == KeywordId::FlexStart;
        return startOrEnd(flowStart != context.FlowReversed);
      }
      case KeywordId::Left:
      case KeywordId::Right:
        return startOrEnd(detail::LeftOrRightIsStart(keyword == KeywordId::Left, context.ContainerAxis,
                                                     context.ContainerWritingMode));
      default: return *FromKeywordId<ContentPosition>(keyword);
    }
  }

  bool ContentAlignment::IsStartward() const noexcept
  {
    switch (static_cast<ContentPosition>(_position))
    {
      case ContentPosition::Normal:
        switch (static_cast<ContentDistribution>(_distribution))
        {
          case ContentDistribution::Default:
          case ContentDistribution::Stretch:
          case ContentDistribution::SpaceBetween: return true;
          default:                                return false;
        }
      case ContentPosition::Start:
      case ContentPosition::Baseline: return true;
      default:                        return false;
    }
  }

  bool ContentAlignment::IsEndward() const noexcept
  {
    auto position = static_cast<ContentPosition>(_position);
    return position == ContentPosition::End || position == ContentPosition::LastBaseline;
  }

  bool ContentAlignment::IsCentered() const noexcept
  {
    return static_cast<ContentPosition>(_position) == ContentPosition::Center
           || static_cast<ContentDistribution>(_distribution) == ContentDistribution::SpaceAround
           || static_cast<ContentDistribution>(_distribution) == ContentDistribution::SpaceEvenly;
  }
}
