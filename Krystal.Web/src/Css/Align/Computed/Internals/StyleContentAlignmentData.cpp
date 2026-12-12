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

#include "Krystal.Web/Css/Align/Computed/Internals/StyleContentAlignmentData.hpp"
#include "Krystal.Web/Css/Align/Computed/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Computed/ContentPosition.hpp"

namespace krys::web
{
  bool StyleContentAlignmentData::IsStartward(Maybe<text::TextDirection> leftRightAxisDirection,
                                              bool isFlexReverse) const noexcept
  {
    switch (static_cast<css::computed::ContentPosition>(_position))
    {
      case css::computed::ContentPosition::Normal:
        switch (static_cast<css::computed::ContentDistribution>(_distribution))
        {
          case css::computed::ContentDistribution::Default:
          case css::computed::ContentDistribution::Stretch:
          case css::computed::ContentDistribution::SpaceBetween: return !isFlexReverse;
          default:                                               return false;
        }
      case css::computed::ContentPosition::Start:
      case css::computed::ContentPosition::Baseline:     return true;
      case css::computed::ContentPosition::End:
      case css::computed::ContentPosition::LastBaseline:
      case css::computed::ContentPosition::Center:       return false;
      case css::computed::ContentPosition::FlexStart:    return !isFlexReverse;
      case css::computed::ContentPosition::FlexEnd:      return isFlexReverse;
      case css::computed::ContentPosition::Left:
        if (leftRightAxisDirection)
        {
          return leftRightAxisDirection == text::TextDirection::LTR;
        }
        return true;
      case css::computed::ContentPosition::Right:
        if (leftRightAxisDirection)
        {
          return leftRightAxisDirection == text::TextDirection::RTL;
        }
        return true;
      default: krys_debug_assert("Invalid css::computed::ContentPosition"); return true;
    }
  }

  bool StyleContentAlignmentData::IsEndward(Maybe<text::TextDirection> leftRightAxisDirection,
                                            bool isFlexReverse) const noexcept
  {
    switch (static_cast<css::computed::ContentPosition>(_position))
    {
      case css::computed::ContentPosition::Normal:
        switch (static_cast<css::computed::ContentDistribution>(_distribution))
        {
          case css::computed::ContentDistribution::Default:
          case css::computed::ContentDistribution::Stretch:
          case css::computed::ContentDistribution::SpaceBetween: return isFlexReverse;
          default:                                               return false;
        }
      case css::computed::ContentPosition::Start:
      case css::computed::ContentPosition::Baseline:
      case css::computed::ContentPosition::Center:       return false;
      case css::computed::ContentPosition::End:
      case css::computed::ContentPosition::LastBaseline: return true;
      case css::computed::ContentPosition::FlexStart:    return isFlexReverse;
      case css::computed::ContentPosition::FlexEnd:      return !isFlexReverse;
      case css::computed::ContentPosition::Left:
        if (leftRightAxisDirection)
        {
          return leftRightAxisDirection == text::TextDirection::RTL;
        }
        return false;
      case css::computed::ContentPosition::Right:
        if (leftRightAxisDirection)
        {
          return leftRightAxisDirection == text::TextDirection::LTR;
        }
        return false;
      default: krys_debug_assert("Invalid css::computed::ContentPosition"); return false;
    }
  }

  bool StyleContentAlignmentData::IsCentered() const noexcept
  {
    return static_cast<css::computed::ContentPosition>(_position) == css::computed::ContentPosition::Center
           || static_cast<css::computed::ContentDistribution>(_distribution)
                == css::computed::ContentDistribution::SpaceAround
           || static_cast<css::computed::ContentDistribution>(_distribution)
                == css::computed::ContentDistribution::SpaceEvenly;
  }
}
