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

#include "Krystal.Web/Css/ScrollAnimations/Computed/SingleAnimationRangeName.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css
{
  computed::SingleAnimationRangeName ConvertValueIdToSingleAnimationRangeName(ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case ValueId::Normal:        return computed::SingleAnimationRangeName::Normal;
      case ValueId::Cover:         return computed::SingleAnimationRangeName::Cover;
      case ValueId::Contain:       return computed::SingleAnimationRangeName::Contain;
      case ValueId::Entry:         return computed::SingleAnimationRangeName::Entry;
      case ValueId::Exit:          return computed::SingleAnimationRangeName::Exit;
      case ValueId::EntryCrossing: return computed::SingleAnimationRangeName::EntryCrossing;
      case ValueId::ExitCrossing:  return computed::SingleAnimationRangeName::ExitCrossing;
      default:                     krys_debug_assert_msg(false, "Unreachable"); return computed::SingleAnimationRangeName::Normal;
    }
  }

  ValueId ConvertSingleAnimationRangeNameToValueId(computed::SingleAnimationRangeName range) noexcept
  {
    switch (range)
    {
      case computed::SingleAnimationRangeName::Normal:        return ValueId::Normal;
      case computed::SingleAnimationRangeName::Cover:         return ValueId::Cover;
      case computed::SingleAnimationRangeName::Contain:       return ValueId::Contain;
      case computed::SingleAnimationRangeName::Entry:         return ValueId::Entry;
      case computed::SingleAnimationRangeName::Exit:          return ValueId::Exit;
      case computed::SingleAnimationRangeName::EntryCrossing: return ValueId::EntryCrossing;
      case computed::SingleAnimationRangeName::ExitCrossing:  return ValueId::ExitCrossing;
      case computed::SingleAnimationRangeName::Omitted:       return ValueId::Invalid;
    }
    krys_debug_assert_msg(false, "Unreachable");
    return ValueId::Normal;
  }

  CSSOMString
    ConvertSingleAnimationRangeNameToRangeString(computed::SingleAnimationRangeName rangeName) noexcept
  {
    switch (rangeName)
    {
      case computed::SingleAnimationRangeName::Normal:        return u8"normal";
      case computed::SingleAnimationRangeName::Omitted:       return u8"omitted";
      case computed::SingleAnimationRangeName::Cover:         return u8"cover";
      case computed::SingleAnimationRangeName::Contain:       return u8"contain";
      case computed::SingleAnimationRangeName::Entry:         return u8"entry";
      case computed::SingleAnimationRangeName::Exit:          return u8"exit";
      case computed::SingleAnimationRangeName::EntryCrossing: return u8"entry-crossing";
      case computed::SingleAnimationRangeName::ExitCrossing:  return u8"exit-crossing";
    }
    krys_debug_assert_msg(false, "Unreachable");
    return u8"normal";
  }

  computed::SingleAnimationRangeName
    ConvertRangeStringToSingleTimelineRangeName(const CSSOMString &rangeString) noexcept
  {
    if (rangeString == u8"cover")
    {
      return computed::SingleAnimationRangeName::Cover;
    }
    if (rangeString == u8"contain")
    {
      return computed::SingleAnimationRangeName::Contain;
    }
    if (rangeString == u8"entry")
    {
      return computed::SingleAnimationRangeName::Entry;
    }
    if (rangeString == u8"exit")
    {
      return computed::SingleAnimationRangeName::Exit;
    }
    if (rangeString == u8"entry-crossing")
    {
      return computed::SingleAnimationRangeName::EntryCrossing;
    }
    if (rangeString == u8"exit-crossing")
    {
      return computed::SingleAnimationRangeName::ExitCrossing;
    }
    return computed::SingleAnimationRangeName::Normal;
  }
}
