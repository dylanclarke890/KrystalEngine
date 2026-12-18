/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CounterStyles/Computed/CounterStyle.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct ListStyleType;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-lists/#propdef-list-style-type
  struct ListStyleType
  {
  private:
    enum class Type : uint8
    {
      CounterStyle,
      String,
      None,
    };

    Type _type {Type::None};
    // The identifier is the string when the type is String and is the @counter-style name when the type is
    // CounterStyle.
    CSSOMStringAtom _identifier {null};

  public:
    ListStyleType(keywords::None) noexcept
    {
    }

    ListStyleType(CSSOMStringAtom &&string) noexcept : _type {Type::String}, _identifier {krys::move(string)}
    {
    }

    ListStyleType(computed::CounterStyle &&counterStyle) noexcept
        : _type {Type::CounterStyle}, _identifier {krys::move(counterStyle.Identifier.Value)}
    {
    }

    // <counter-style> specific constructors.

    ListStyleType(keywords::Circle) noexcept
        : ListStyleType {computed::CounterStyle {{CSSOMStringAtom {css::ToString(keywords::Circle::Value)}}}}
    {
    }

    ListStyleType(keywords::Decimal) noexcept
        : ListStyleType {computed::CounterStyle {{CSSOMStringAtom {css::ToString(keywords::Decimal::Value)}}}}
    {
    }

    ListStyleType(keywords::Disc) noexcept
        : ListStyleType {computed::CounterStyle {{CSSOMStringAtom {css::ToString(keywords::Disc::Value)}}}}
    {
    }

    ListStyleType(keywords::Square) noexcept
        : ListStyleType {computed::CounterStyle {{CSSOMStringAtom {css::ToString(keywords::Square::Value)}}}}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return _type == Type::None;
    }

    KRYS_NODISCARD bool IsCounterStyle() const noexcept
    {
      return _type == Type::CounterStyle;
    }

    KRYS_NODISCARD bool IsString() const noexcept
    {
      return _type == Type::String;
    }

    // <counter-style> specific predicates.

    KRYS_NODISCARD bool IsCircle() const noexcept;

    KRYS_NODISCARD bool IsDisc() const noexcept;

    KRYS_NODISCARD bool IsDecimal() const noexcept;

    KRYS_NODISCARD bool IsSquare() const noexcept;

    KRYS_NODISCARD Maybe<computed::CounterStyle> TryCounterStyle() const noexcept
    {
      return IsCounterStyle() ? Maybe<computed::CounterStyle> {computed::CounterStyle {{_identifier}}} : null;
    }

    KRYS_NODISCARD Maybe<CSSOMStringAtom> TryString() const noexcept
    {
      return IsString() ? Maybe<CSSOMStringAtom> {_identifier} : null;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      switch (_type)
      {
        case Type::None:         return visitor(keywords::None {});
        case Type::String:       return visitor(_identifier);
        case Type::CounterStyle: return visitor(computed::CounterStyle {{_identifier}});
      }
      krys_unreachable();
    }

    KRYS_NODISCARD bool operator==(const ListStyleType &) const noexcept = default;
  };

  KRYS_NODISCARD inline ListStyleType InitialListStyleType() noexcept
  {
    return keywords::Disc {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ListStyleType>
  {
    KRYS_NODISCARD computed::ListStyleType operator()(const specified::ListStyleType &) noexcept;
  };

  template <>
  struct Shape<computed::ListStyleType> : VariantShape
  {
  };
}
