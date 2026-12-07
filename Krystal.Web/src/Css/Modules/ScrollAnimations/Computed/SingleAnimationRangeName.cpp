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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRangeName.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::style
{
  css::computed::SingleAnimationRangeName
    ConvertValueIdToSingleAnimationRangeName(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Normal:        return css::computed::SingleAnimationRangeName::Normal;
      case css::ValueId::Cover:         return css::computed::SingleAnimationRangeName::Cover;
      case css::ValueId::Contain:       return css::computed::SingleAnimationRangeName::Contain;
      case css::ValueId::Entry:         return css::computed::SingleAnimationRangeName::Entry;
      case css::ValueId::Exit:          return css::computed::SingleAnimationRangeName::Exit;
      case css::ValueId::EntryCrossing: return css::computed::SingleAnimationRangeName::EntryCrossing;
      case css::ValueId::ExitCrossing:  return css::computed::SingleAnimationRangeName::ExitCrossing;
      default:
        krys_debug_assert_msg(false, "Unreachable");
        return css::computed::SingleAnimationRangeName::Normal;
    }
  }

  css::ValueId
    ConvertSingleAnimationRangeNameToValueId(css::computed::SingleAnimationRangeName range) noexcept
  {
    switch (range)
    {
      case css::computed::SingleAnimationRangeName::Normal:        return css::ValueId::Normal;
      case css::computed::SingleAnimationRangeName::Cover:         return css::ValueId::Cover;
      case css::computed::SingleAnimationRangeName::Contain:       return css::ValueId::Contain;
      case css::computed::SingleAnimationRangeName::Entry:         return css::ValueId::Entry;
      case css::computed::SingleAnimationRangeName::Exit:          return css::ValueId::Exit;
      case css::computed::SingleAnimationRangeName::EntryCrossing: return css::ValueId::EntryCrossing;
      case css::computed::SingleAnimationRangeName::ExitCrossing:  return css::ValueId::ExitCrossing;
      case css::computed::SingleAnimationRangeName::Omitted:       return css::ValueId::Invalid;
    }
    krys_debug_assert_msg(false, "Unreachable");
    return css::ValueId::Normal;
  }

  CSSOMString
    ConvertSingleAnimationRangeNameToRangeString(css::computed::SingleAnimationRangeName rangeName) noexcept
  {
    switch (rangeName)
    {
      case css::computed::SingleAnimationRangeName::Normal:        return u8"normal";
      case css::computed::SingleAnimationRangeName::Omitted:       return u8"omitted";
      case css::computed::SingleAnimationRangeName::Cover:         return u8"cover";
      case css::computed::SingleAnimationRangeName::Contain:       return u8"contain";
      case css::computed::SingleAnimationRangeName::Entry:         return u8"entry";
      case css::computed::SingleAnimationRangeName::Exit:          return u8"exit";
      case css::computed::SingleAnimationRangeName::EntryCrossing: return u8"entry-crossing";
      case css::computed::SingleAnimationRangeName::ExitCrossing:  return u8"exit-crossing";
    }
    krys_debug_assert_msg(false, "Unreachable");
    return u8"normal";
  }

  css::computed::SingleAnimationRangeName
    ConvertRangeStringToSingleTimelineRangeName(const CSSOMString &rangeString) noexcept
  {
    if (rangeString == u8"cover")
    {
      return css::computed::SingleAnimationRangeName::Cover;
    }
    if (rangeString == u8"contain")
    {
      return css::computed::SingleAnimationRangeName::Contain;
    }
    if (rangeString == u8"entry")
    {
      return css::computed::SingleAnimationRangeName::Entry;
    }
    if (rangeString == u8"exit")
    {
      return css::computed::SingleAnimationRangeName::Exit;
    }
    if (rangeString == u8"entry-crossing")
    {
      return css::computed::SingleAnimationRangeName::EntryCrossing;
    }
    if (rangeString == u8"exit-crossing")
    {
      return css::computed::SingleAnimationRangeName::ExitCrossing;
    }
    return css::computed::SingleAnimationRangeName::Normal;
  }
}
