/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"

namespace krys::web::css::computed
{
  /// @see https://svgwg.org/svg2-draft/painting.html#FillRuleProperty
  enum class FillRule : bool
  {
    Nonzero,
    Evenodd,
  };

  consteval FillRule MaxEnumValue(FillRule) noexcept
  {
    return FillRule::Evenodd;
  }

  consteval auto EnumKeywords(FillRule) noexcept
  {
    return KeywordTable<FillRule>({
      {FillRule::Nonzero, KeywordId::Nonzero},
      {FillRule::Evenodd, KeywordId::Evenodd},
    });
  }

  KRYS_NODISCARD constexpr FillRule InitialFillRule() noexcept
  {
    return FillRule::Nonzero;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FillRule>
  {
    KRYS_NODISCARD constexpr krys::WindRule operator()(computed::FillRule value) const noexcept
    {
      switch (value)
      {
        case computed::FillRule::Nonzero: return krys::WindRule::NonZero;
        case computed::FillRule::Evenodd: return krys::WindRule::EvenOdd;
      }
      krys_unreachable();
    }
  };
}
