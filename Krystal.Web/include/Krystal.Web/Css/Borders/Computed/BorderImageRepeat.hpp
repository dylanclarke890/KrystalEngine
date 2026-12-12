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

#pragma once

#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  struct BorderImageRepeat;
}

namespace krys::web::css::computed
{
  /// @brief How a border or mask border image's edges and middle fill their areas.
  // https://drafts.csswg.org/css-backgrounds-3/#border-image-repeat
  enum class NinePieceImageRule : uint8
  {
    Stretch,
    Round,
    Space,
    Repeat,
  };

  consteval auto EnumKeywords(NinePieceImageRule) noexcept
  {
    return KeywordTable<NinePieceImageRule>({
      {NinePieceImageRule::Stretch, KeywordId::Stretch},
      {NinePieceImageRule::Round, KeywordId::Round},
      {NinePieceImageRule::Space, KeywordId::Space},
      {NinePieceImageRule::Repeat, KeywordId::Repeat},
    });
  }

  // <'border-image-repeat'> = [ stretch | repeat | round | space ]{1,2}
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-repeat
  struct BorderImageRepeat
  {
    SpaceSeparated<Coalescing<WidthAndHeight<NinePieceImageRule>>> Values {NinePieceImageRule::Stretch,
                                                                           NinePieceImageRule::Stretch};

    constexpr BorderImageRepeat(
      SpaceSeparated<Coalescing<WidthAndHeight<NinePieceImageRule>>> values) noexcept
        : Values {values}
    {
    }

    constexpr BorderImageRepeat(NinePieceImageRule horizontalRule, NinePieceImageRule verticalRule) noexcept
        : Values {horizontalRule, verticalRule}
    {
    }

    constexpr BorderImageRepeat(NinePieceImageRule rule) noexcept : Values {rule, rule}
    {
    }

    constexpr BorderImageRepeat(keywords::Stretch) noexcept : BorderImageRepeat {NinePieceImageRule::Stretch}
    {
    }

    constexpr BorderImageRepeat(keywords::Repeat) noexcept : BorderImageRepeat {NinePieceImageRule::Repeat}
    {
    }

    constexpr BorderImageRepeat(keywords::Round) noexcept : BorderImageRepeat {NinePieceImageRule::Round}
    {
    }

    constexpr BorderImageRepeat(keywords::Space) noexcept : BorderImageRepeat {NinePieceImageRule::Space}
    {
    }

    KRYS_NODISCARD constexpr NinePieceImageRule HorizontalRule() const noexcept
    {
      return Values->Width();
    }

    KRYS_NODISCARD constexpr NinePieceImageRule VerticalRule() const noexcept
    {
      return Values->Height();
    }

    KRYS_NODISCARD constexpr bool operator==(const BorderImageRepeat &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BorderImageRepeat, Values);
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::BorderImageRepeat>
  {
    KRYS_NODISCARD computed::BorderImageRepeat operator()(const specified::BorderImageRepeat &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::BorderImageRepeat)
