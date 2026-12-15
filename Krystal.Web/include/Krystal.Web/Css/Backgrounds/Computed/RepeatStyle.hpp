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

#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct RepeatStyle;
}

namespace krys::web::css::computed
{
  /// @brief How a background or mask layer repeats along one axis.
  // https://drafts.csswg.org/css-backgrounds-3/#typedef-repetition
  enum class FillRepeat : uint8
  {
    Repeat,
    NoRepeat,
    Round,
    Space,
  };

  consteval auto EnumKeywords(FillRepeat) noexcept
  {
    return KeywordTable<FillRepeat>({
      {FillRepeat::Repeat, KeywordId::Repeat},
      {FillRepeat::NoRepeat, KeywordId::NoRepeat},
      {FillRepeat::Round, KeywordId::Round},
      {FillRepeat::Space, KeywordId::Space},
    });
  }

  // <repeat-style> = repeat-x@(alias=[repeat no-repeat]) | repeat-y@(alias=[no-repeat repeat]) | [repeat |
  // space | round | no-repeat]{1,2} https://www.w3.org/TR/css-backgrounds-3/#typedef-repeat-style
  struct RepeatStyle
  {
    SpaceSeparated<Coalescing<XAndY<FillRepeat>>> Values;

    KRYS_NODISCARD FillRepeat X() const noexcept
    {
      return Values->x();
    }

    KRYS_NODISCARD FillRepeat Y() const noexcept
    {
      return Values->y();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (X() == Y())
      {
        return visitor(X());
      }
      if (X() == FillRepeat::Repeat && Y() == FillRepeat::NoRepeat)
      {
        return visitor(keywords::RepeatX {});
      }
      if (X() == FillRepeat::NoRepeat && Y() == FillRepeat::Repeat)
      {
        return visitor(keywords::RepeatY {});
      }
      return visitor(Values);
    }

    KRYS_NODISCARD bool operator==(const RepeatStyle &) const noexcept = default;

    bool operator==(FillRepeat other) const noexcept
    {
      return X() == other && Y() == other;
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::RepeatStyle>
  {
    KRYS_NODISCARD computed::RepeatStyle operator()(const specified::RepeatStyle &) noexcept;
  };

  template <>
  struct Shape<computed::RepeatStyle> : VariantShape
  {
  };
}
