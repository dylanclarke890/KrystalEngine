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

#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Which way an animation runs on each iteration.
  // <single-animation-direction> = normal | reverse | alternate | alternate-reverse
  // https://drafts.csswg.org/css-animations-1/#propdef-animation-direction
  enum class AnimationDirection : uint8
  {
    Normal,
    Alternate,
    Reverse,
    AlternateReverse,
  };

  consteval AnimationDirection MaxEnumValue(AnimationDirection) noexcept
  {
    return AnimationDirection::AlternateReverse;
  }

  consteval auto EnumKeywords(AnimationDirection) noexcept
  {
    return KeywordTable<AnimationDirection>({
      {AnimationDirection::Normal, KeywordId::Normal},
      {AnimationDirection::Alternate, KeywordId::Alternate},
      {AnimationDirection::Reverse, KeywordId::Reverse},
      {AnimationDirection::AlternateReverse, KeywordId::AlternateReverse},
    });
  }
}
