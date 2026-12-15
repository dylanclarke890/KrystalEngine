/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include <initializer_list>
#include <utility>

namespace krys::web::css::computed
{
  /// @brief A set of keywords, or the single keyword @p TKeyword, which is stored as the empty set.
  /// @tparam TDerived The type that derives from it.
  template <typename TDerived, IsEnum TEnum, typename TKeyword>
  struct EnumSetOrKeyword
  {
    using Base = EnumSetOrKeyword;
    using Set = SpaceSeparated<EnumSet<TEnum>>;
    using Keyword = TKeyword;
    /// @brief What `ToRaw` gives and `FromRaw` takes.
    using RawType = typename EnumSet<TEnum>::StorageType;
    using value_type = TEnum;

  protected:
    Set _value;

  public:
    constexpr EnumSetOrKeyword(Keyword) noexcept
    {
    }

    constexpr EnumSetOrKeyword(Set set) noexcept : _value {krys::move(set)}
    {
    }

    constexpr EnumSetOrKeyword(value_type value) noexcept : _value {value}
    {
    }

    constexpr EnumSetOrKeyword(std::initializer_list<value_type> values) noexcept : _value {values}
    {
    }

    /// @brief The set of the values @p keywords name in @p TEnum's `EnumKeywords`.
    template <KeywordId... C>
    requires(sizeof...(C) > 0)
    constexpr EnumSetOrKeyword(css::Keyword<C>... keywords) noexcept
        : EnumSetOrKeyword {{FromKeyword<TEnum>(keywords)...}}
    {
    }

    KRYS_NODISCARD constexpr static TDerived FromRaw(typename EnumSet<TEnum>::StorageType rawValue) noexcept
    {
      return Set {EnumSet<TEnum>::FromRaw(rawValue)};
    }

    KRYS_NODISCARD constexpr typename EnumSet<TEnum>::StorageType ToRaw() const noexcept
    {
      return _value->ToRaw();
    }

    KRYS_NODISCARD constexpr bool IsKeyword() const noexcept
    {
      return _value.empty();
    }

    KRYS_NODISCARD constexpr bool Contains(value_type value) const noexcept
    {
      return _value.contains(value);
    }

    KRYS_NODISCARD constexpr bool ContainsAny(EnumSet<value_type> values) const noexcept
    {
      return _value->ContainsAny(values);
    }

    template <typename... F>
    KRYS_NODISCARD constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsKeyword())
      {
        return visitor(Keyword {});
      }
      return visitor(_value);
    }

    KRYS_NODISCARD constexpr bool operator==(const EnumSetOrKeyword &) const noexcept = default;
  };

  /// @brief The `EnumSetOrKeyword` a value derives from.
  struct EnumSetOrKeywordBaseOf
  {
    template <typename TDerived, IsEnum TEnum, typename TKeyword>
    KRYS_NODISCARD constexpr const EnumSetOrKeyword<TDerived, TEnum, TKeyword> &
      operator()(const EnumSetOrKeyword<TDerived, TEnum, TKeyword> &value) const noexcept
    {
      return value;
    }
  };

  /// @brief A type that derives from `EnumSetOrKeyword`.
  template <typename T>
  concept EnumSetOrKeywordDerived = HasDeducibleBase<T, EnumSetOrKeywordBaseOf>;
}

namespace krys::web::css::traits
{
  /// @brief A class derived from `EnumSetOrKeyword` is handled as its keyword or its set.
  template <computed::EnumSetOrKeywordDerived T>
  struct Shape<T> : VariantShape
  {
  };
}
