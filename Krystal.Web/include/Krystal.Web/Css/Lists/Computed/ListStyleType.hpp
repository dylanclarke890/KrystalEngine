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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CounterStyles/Computed/CounterStyle.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct ListStyleType;
}

namespace krys::web::css::computed
{
  // <'list-style-type'> = <counter-style> | <string> | none
  // https://drafts.csswg.org/css-lists/#propdef-list-style-type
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
    ListStyleType(css::keywords::None) noexcept
    {
    }

    ListStyleType(CSSOMStringAtom &&string) noexcept : _type {Type::String}, _identifier {krys::move(string)}
    {
    }

    ListStyleType(css::computed::CounterStyle &&counterStyle) noexcept
        : _type {Type::CounterStyle}, _identifier {krys::move(counterStyle.Identifier.Value)}
    {
    }

    // <counter-style> specific constructors.

    ListStyleType(css::keywords::Circle) noexcept
        : ListStyleType {
            css::computed::CounterStyle {{CSSOMStringAtom {css::ToString(css::keywords::Circle::Value)}}}}
    {
    }

    ListStyleType(css::keywords::Decimal) noexcept
        : ListStyleType {
            css::computed::CounterStyle {{CSSOMStringAtom {css::ToString(css::keywords::Decimal::Value)}}}}
    {
    }

    ListStyleType(css::keywords::Disc) noexcept
        : ListStyleType {
            css::computed::CounterStyle {{CSSOMStringAtom {css::ToString(css::keywords::Disc::Value)}}}}
    {
    }

    ListStyleType(css::keywords::Square) noexcept
        : ListStyleType {
            css::computed::CounterStyle {{CSSOMStringAtom {css::ToString(css::keywords::Square::Value)}}}}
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

    KRYS_NODISCARD Maybe<css::computed::CounterStyle> TryCounterStyle() const noexcept
    {
      return IsCounterStyle()
               ? Maybe<css::computed::CounterStyle> {css::computed::CounterStyle {{_identifier}}}
               : null;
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
        case Type::None:         return visitor(css::keywords::None {});
        case Type::String:       return visitor(_identifier);
        case Type::CounterStyle: return visitor(css::computed::CounterStyle {{_identifier}});
      }
      krys_unreachable();
    }

    KRYS_NODISCARD bool operator==(const ListStyleType &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ListStyleType>
  {
    KRYS_NODISCARD computed::ListStyleType operator()(const specified::ListStyleType &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ListStyleType)
