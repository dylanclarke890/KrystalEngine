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
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Generic/EnumSetOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct MarginTrim;
}

namespace krys::web::css::computed
{
  // <'margin-trim'> = none | [ block || inline ] | [ block-start || inline-start || block-end || inline-end ]
  // https://drafts.csswg.org/css-box/#margin-trim

  enum class MarginTrimSide : uint8
  {
    BlockStart,
    InlineStart,
    BlockEnd,
    InlineEnd,
  };

  consteval auto EnumKeywords(MarginTrimSide) noexcept
  {
    return KeywordTable<MarginTrimSide>({
      {MarginTrimSide::BlockStart, ValueId::BlockStart},
      {MarginTrimSide::InlineStart, ValueId::InlineStart},
      {MarginTrimSide::BlockEnd, ValueId::BlockEnd},
      {MarginTrimSide::InlineEnd, ValueId::InlineEnd},
    });
  }

  struct MarginTrim : EnumSetOrKeyword<MarginTrim, MarginTrimSide, keywords::None>
  {
    using Base::Base;

    KRYS_NODISCARD constexpr bool IsNone() const noexcept
    {
      return IsKeyword();
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(css::keywords::None {});
      }

      // Handle "block", "inline" and "block inline" shorthands
      if (_value->ContainsAll({MarginTrimSide::BlockStart, MarginTrimSide::BlockEnd})
          && !_value->ContainsAny({MarginTrimSide::InlineStart, MarginTrimSide::InlineEnd}))
      {
        return visitor(css::keywords::Block {});
      }
      if (_value->ContainsAll({MarginTrimSide::InlineStart, MarginTrimSide::InlineEnd})
          && !_value->ContainsAny({MarginTrimSide::BlockStart, MarginTrimSide::BlockEnd}))
      {
        return visitor(css::keywords::Inline {});
      }
      if (_value->ContainsAll({MarginTrimSide::BlockStart, MarginTrimSide::BlockEnd,
                               MarginTrimSide::InlineStart, MarginTrimSide::InlineEnd}))
      {
        return visitor(css::CreateSpaceSeparated(css::keywords::Block {}, css::keywords::Inline {}));
      }

      return visitor(_value);
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::MarginTrim>
  {
    KRYS_NODISCARD computed::MarginTrim operator()(const specified::MarginTrim &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::MarginTrim)
