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
#include "Krystal.Web/Css/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/Css/Values/Generic/EnumSetOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct Contain;
}

namespace krys::web::css::computed
{
  // <'contain'> = none | strict@(aliased-to=[size layout paint style]) | content@(aliased-to=[layout paint
  // style]) | [ [size | inline-size] || layout || style || paint ]
  // https://drafts.csswg.org/css-contain-2/#contain-property

  enum class ContainValue : uint8
  {
    Size,
    InlineSize,
    Layout,
    Style,
    Paint,
  };

  consteval ContainValue MaxEnumValue(ContainValue) noexcept
  {
    return ContainValue::Paint;
  }

  consteval auto EnumKeywords(ContainValue) noexcept
  {
    return KeywordTable<ContainValue>({
      {ContainValue::Size, ValueId::Size},
      {ContainValue::InlineSize, ValueId::InlineSize},
      {ContainValue::Layout, ValueId::Layout},
      {ContainValue::Style, ValueId::Style},
      {ContainValue::Paint, ValueId::Paint},
    });
  }

  struct Contain : EnumSetOrKeyword<Contain, ContainValue, keywords::None>
  {
    constexpr static Set Strict {ContainValue::Size, ContainValue::Layout, ContainValue::Style,
                                 ContainValue::Paint};
    constexpr static Set Content {ContainValue::Layout, ContainValue::Style, ContainValue::Paint};

    using Base::Base;

    constexpr Contain(keywords::Strict) noexcept : Base {Strict}
    {
    }

    constexpr Contain(keywords::Content) noexcept : Base {Content}
    {
    }

    KRYS_NODISCARD constexpr bool IsNone() const noexcept
    {
      return IsKeyword();
    }

    constexpr void Add(krys::EnumSet<value_type> values) noexcept
    {
      _value->Add(values);
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(keywords::None {});
      }

      // Handle "strict" and "content" shorthands
      if (_value == Strict)
      {
        return visitor(keywords::Strict {});
      }
      if (_value == Content)
      {
        return visitor(keywords::Content {});
      }

      return visitor(_value);
    }
  };

  /// @brief The containment a box gets: @p contain's, plus what @p containerType applies.
  // https://drafts.csswg.org/css-contain-3/#valdef-container-type-size
  KRYS_NODISCARD Contain UsedContain(Contain contain, ContainerType containerType) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::Contain>
  {
    KRYS_NODISCARD computed::Contain operator()(const specified::Contain &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Contain)
