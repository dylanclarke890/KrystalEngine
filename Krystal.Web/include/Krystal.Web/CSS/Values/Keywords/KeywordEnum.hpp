/*
 * Copyright (C) 2007 Alexey Proskuryakov <ap@nypop.com>.
 * Copyright (C) 2008-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (C) 2009 Jeff Schiller <codedread@gmail.com>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include <tuple>

/// @file
/// @brief Enums whose enumerators are CSS keywords.
///
/// An enum declares its keywords with an ADL hook after it, in its namespace:
///
/// consteval auto EnumKeywords(Visibility) noexcept
/// {
///   return KeywordTable<Visibility>({
///     {Visibility::Visible, KeywordId::Visible},
///     {Visibility::Hidden, KeywordId::Hidden},
///     {Visibility::Collapse, KeywordId::Collapse},
///   });
/// }
///
/// Its parsing, its conversion from a specified value, its serialisation and its blending (none between two
/// keywords) follow from that. An enumerator
/// with several keywords is written out as the first. One that only the engine sets has none.
///
/// A property whose specified and computed values are the same keywords uses one enum for both, if each
/// enumerator has a single keyword.

namespace krys::web::css
{
  namespace traits
  {
    template <typename T>
    struct Serialise;

    template <typename T>
    struct ToComputed;
  }

  /// @brief An enum with an `EnumKeywords`.
  template <typename T>
  concept KeywordEnum = IsEnum<T> && requires { EnumKeywords(T {}); };

  template <IsEnum T>
  struct EnumKeyword
  {
    T Value;
    KeywordId Keyword;
  };

  namespace detail
  {
    /// @brief Not constexpr, so that a table with the same keyword twice doesn't compile.
    void KeywordIsInTableTwice() noexcept;

    template <IsEnum T>
    constexpr inline auto KeywordsOf = EnumKeywords(T {});
  }

  /// @brief Makes what an enum's `EnumKeywords` returns.
  template <IsEnum T, size_t N>
  KRYS_NODISCARD consteval Array<EnumKeyword<T>, N> KeywordTable(const EnumKeyword<T> (&entries)[N]) noexcept
  {
    Array<EnumKeyword<T>, N> table {};
    for (auto i = 0uz; i < N; ++i)
    {
      for (auto j = 0uz; j < i; ++j)
      {
        if (entries[j].Keyword == entries[i].Keyword)
        {
          detail::KeywordIsInTableTwice();
        }
      }
      table[i] = entries[i];
    }
    return table;
  }

  /// @brief Whether no two keywords stand for the same enumerator, so that a @p T gives the one it's from.
  template <KeywordEnum T>
  KRYS_NODISCARD consteval bool HasSingleKeywords() noexcept
  {
    const auto &table = detail::KeywordsOf<T>;
    for (auto i = 0uz; i < table.size(); ++i)
    {
      for (auto j = 0uz; j < i; ++j)
      {
        if (table[j].Value == table[i].Value)
        {
          return false;
        }
      }
    }
    return true;
  }

  /// @brief The keyword @p value is written out as.
  template <IsEnum T>
  KRYS_NODISCARD constexpr KeywordId ToKeywordId(T value) noexcept
  {
    for (const auto &entry : detail::KeywordsOf<T>)
    {
      if (entry.Value == value)
      {
        return entry.Keyword;
      }
    }
    krys_debug_assert_msg(false, "The enumerator has no keyword");
    return KeywordId::Invalid;
  }

  /// @brief The @p T that @p keyword stands for, or null if it isn't one of its keywords.
  template <IsEnum T>
  KRYS_NODISCARD constexpr Maybe<T> FromKeywordId(KeywordId keyword) noexcept
  {
    for (const auto &entry : detail::KeywordsOf<T>)
    {
      if (entry.Keyword == keyword)
      {
        return entry.Value;
      }
    }
    return null;
  }

  /// @brief The @p T that a keyword known from its type stands for, which must be in the enum's table.
  template <IsEnum T, KeywordId C>
  KRYS_NODISCARD constexpr T FromKeyword(Keyword<C>) noexcept
  {
    constexpr auto Value = FromKeywordId<T>(C);
    static_assert(Value.has_value(), "The enum's EnumKeywords doesn't have this keyword");
    return *Value;
  }
}

namespace krys::web::css
{
  namespace detail
  {
    /// @brief Converts a specified keyword, another keyword enum, or a variant or wrapper of them, to the
    /// enum @p T. They must all be in the enum's table. `ToComputed<T>` is this, unless an enum specialises
    /// it to convert more, deriving from this.
    template <IsEnum T>
    struct ToComputedEnum
    {
      template <KeywordId C>
      KRYS_NODISCARD T operator()(const Keyword<C> &keyword) noexcept
      {
        return FromKeyword<T>(keyword);
      }

      /// @brief Converts another keyword enum by its keyword, which must be in this enum's table.
      template <KeywordEnum TValue>
      requires(!SameType<TValue, T>)
      KRYS_NODISCARD T operator()(TValue value) noexcept
      {
        auto converted = FromKeywordId<T>(ToKeywordId(value));
        krys_debug_assert_msg(converted.has_value(), "The enum's EnumKeywords doesn't have this keyword");
        return *converted;
      }

      template <VariantLike TValue>
      KRYS_NODISCARD T operator()(const TValue &value) noexcept
      {
        return krys::SwitchOn(value, [](const auto &keyword) { return traits::ToComputed<T> {}(keyword); });
      }

      template <TupleLike TValue>
      requires(PartCount<TValue> == 1uz)
      KRYS_NODISCARD T operator()(const TValue &value) noexcept
      {
        return traits::ToComputed<T> {}(GetPart<0>(value));
      }
    };
  }
}

namespace krys::web::css::traits
{
  template <KeywordEnum T>
  struct Parse<T>
  {
    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &) noexcept
    {
      for (const auto &entry : detail::KeywordsOf<T>)
      {
        if (detail::ConsumeKeyword(tokens, entry.Keyword, state))
        {
          return entry.Value;
        }
      }
      return null;
    }
  };

  template <KeywordEnum T>
  struct CollectDependencies<T>
  {
    constexpr void operator()(ComputedStyleDependencies &, T) noexcept
    {
    }
  };

  /// @brief Keywords don't interpolate: only the same keyword blends, to itself.
  template <KeywordEnum T>
  struct Blend<T>
  {
    KRYS_NODISCARD constexpr static bool CanBlend(T from, T to) noexcept
    {
      return from == to;
    }

    template <typename TContext>
    KRYS_NODISCARD constexpr T operator()(T from, T, const TContext &) noexcept
    {
      return from;
    }
  };

  template <IsEnum T>
  struct Serialise<T>
  {
    void operator()(StringBuilder &builder, T value) noexcept
    {
      builder.Append(ToLower(ToKeywordId(value)));
    }
  };

  /// @brief Converts a specified keyword, another keyword enum, or a variant or wrapper of them. They must
  /// all be in the enum's table.
  template <IsEnum T>
  struct ToComputed<T> : css::detail::ToComputedEnum<T>
  {
  };
}
