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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollAxis.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/Types/ScrollFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::computed
{
  /// @brief The scroll container a `scroll()` timeline follows.
  // https://drafts.csswg.org/scroll-animations-1/#typedef-scroller
  enum class Scroller : uint8
  {
    Nearest,
    Root,
    Self,
  };

  consteval auto EnumKeywords(Scroller) noexcept
  {
    return KeywordTable<Scroller>({
      {Scroller::Nearest, KeywordId::Nearest},
      {Scroller::Root, KeywordId::Root},
      {Scroller::Self, KeywordId::Self},
    });
  }

  // <scroll()> = scroll( [ <scroller> || <axis> ]? )
  // https://www.w3.org/TR/scroll-animations-1/#funcdef-scroll
  struct ScrollFunctionParameters
  {
    css::computed::Scroller Scroller;
    ScrollAxis Axis;

    KRYS_NODISCARD bool operator==(const ScrollFunctionParameters &) const noexcept = default;
  };

  using ScrollFunction = FunctionNotation<KeywordId::Scroll, ScrollFunctionParameters>;
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::ScrollFunctionParameters>
  {
    void operator()(StringBuilder &, const computed::ScrollFunctionParameters &) noexcept;
  };
}

namespace krys::web::css
{
  KRYS_NODISCARD computed::ScrollFunction
    ToComputedScrollFunction(const specified::ScrollFunction &value) noexcept;
}
