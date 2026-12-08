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
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ValueSeparator.hpp"
#include "Krystal.Web/Css/Values/Modifiers/WrappedValue.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/RangeLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include <array>
#include <cstddef>
#include <tuple>
#include <utility>

namespace krys::web::css
{
  namespace detail
  {
    template <typename T>
    using SeparatedBase = conditional_t<RangeLike<T>, WrappedRange<T>, WrappedTuple<T>>;
  }

  /// @brief A list, tuple or other container, with @p TSeparator between its values. They're reached with `*`
  /// and `->`, and lists can also be read directly.
  template <ValueSeparator TSeparator, typename T>
  struct Separated : detail::SeparatedBase<T>
  {
    using Base = detail::SeparatedBase<T>;
    using Base::Base;

    /// @brief A `Coalescing` value whose parts are all @p all.
    template <typename U>
    requires(IsSpecializationOf<T, Coalescing> && !OneOf<U, T, Separated<TSeparator, T>>
             && ConvertibleTo<const U &, T>)
    constexpr Separated(const U &all) noexcept : Base(T(all))
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const Separated &) const noexcept = default;
  };

  /// @brief `a b`
  template <typename T>
  using SpaceSeparated = Separated<ValueSeparator::Space, T>;

  /// @brief `a, b`
  template <typename T>
  using CommaSeparated = Separated<ValueSeparator::Comma, T>;

  /// @brief `a / b`
  template <typename T>
  using SlashSeparated = Separated<ValueSeparator::Slash, T>;

  /// @brief A tuple of @p parts, with spaces between them.
  template <typename... Ts>
  KRYS_NODISCARD constexpr auto CreateSpaceSeparated(Ts &&...parts) noexcept
  {
    using Tuple = std::tuple<remove_cvref_t<Ts>...>;
    return SpaceSeparated<Tuple>(Tuple(std::forward<Ts>(parts)...));
  }

  template <size_t I, ValueSeparator TSeparator, typename T>
  KRYS_NODISCARD constexpr const auto &get(const Separated<TSeparator, T> &value) noexcept
  {
    using std::get;
    return get<I>(*value);
  }

  template <ValueSeparator TSeparator, typename T>
  constexpr inline bool TreatAsRangeLike<Separated<TSeparator, T>> = RangeLike<T>;

  template <ValueSeparator TSeparator, typename T>
  constexpr inline bool TreatAsTupleLike<Separated<TSeparator, T>> = TupleLike<T>;
}

namespace krys::web::css::traits
{
  template <ValueSeparator TSeparator, typename T>
  struct Serialise<Separated<TSeparator, T>> : SerialiseSeparated<TSeparator>
  {
  };

  template <ValueSeparator TSeparator, typename T>
  struct Serialise<Separated<TSeparator, Coalescing<T>>> : SerialiseCoalescing<TSeparator>
  {
  };
}

namespace std
{
  template <krys::web::css::ValueSeparator TSeparator, typename T>
  requires krys::web::css::TupleLike<T>
  struct tuple_size<krys::web::css::Separated<TSeparator, T>> : tuple_size<T>
  {
  };

  template <size_t I, krys::web::css::ValueSeparator TSeparator, typename T>
  requires krys::web::css::TupleLike<T>
  struct tuple_element<I, krys::web::css::Separated<TSeparator, T>> : tuple_element<I, T>
  {
  };
}

namespace krys::web::css
{
  namespace detail
  {
    /// @return Whether @p separator was next. A space always is, as the tokens skip whitespace.
    KRYS_NODISCARD bool ConsumeSeparator(TokenRange &tokens, ValueSeparator separator) noexcept;
  }
}

namespace krys::web::css::traits
{
  /// @brief One or more items.
  template <ValueSeparator TSeparator, RangeLike T>
  struct Parse<Separated<TSeparator, T>>
  {
    KRYS_NODISCARD Maybe<Separated<TSeparator, T>> operator()(TokenRange &tokens, PropertyParserState &state,
                                                              const NumberParsingOptions &options) noexcept
    {
      auto rangeCopy = tokens;
      T list;
      do
      {
        auto item = css::Parse<typename T::value_type>(rangeCopy, state, options);
        if (!item)
        {
          if (TSeparator == ValueSeparator::Space && !list.empty())
          {
            break;
          }
          return null;
        }
        list.push_back(krys::move(*item));
      } while (detail::ConsumeSeparator(rangeCopy, TSeparator));

      tokens = rangeCopy;
      return Separated<TSeparator, T> {krys::move(list)};
    }
  };

  /// @brief Every part in turn. Those that are a `Maybe` can be missing, along with the separator before
  /// them.
  template <ValueSeparator TSeparator, TupleLike T>
  struct Parse<Separated<TSeparator, T>>
  {
    KRYS_NODISCARD Maybe<Separated<TSeparator, T>> operator()(TokenRange &tokens, PropertyParserState &state,
                                                              const NumberParsingOptions &options) noexcept
    {
      return ParseParts(tokens, state, options, std::make_index_sequence<std::tuple_size_v<T>> {});
    }

  private:
    template <size_t... I>
    KRYS_NODISCARD static Maybe<Separated<TSeparator, T>>
      ParseParts(TokenRange &tokens, PropertyParserState &state, const NumberParsingOptions &options,
                 std::index_sequence<I...>) noexcept
    {
      auto rangeCopy = tokens;
      std::tuple<Maybe<std::tuple_element_t<I, T>>...> parts;
      if (!(ParsePart(std::get<I>(parts), rangeCopy, state, options, I == 0uz) && ...))
      {
        return null;
      }

      tokens = rangeCopy;
      return Separated<TSeparator, T> {krys::move(*std::get<I>(parts))...};
    }

    template <typename TPart>
    KRYS_NODISCARD static bool ParsePart(Maybe<TPart> &part, TokenRange &tokens, PropertyParserState &state,
                                         const NumberParsingOptions &options, bool isFirst) noexcept
    {
      const bool hasSeparator = isFirst || detail::ConsumeSeparator(tokens, TSeparator);
      if constexpr (OptionalLike<TPart>)
      {
        part.emplace();
        if (!hasSeparator)
        {
          return true;
        }
        if (auto value = css::Parse<typename TPart::value_type>(tokens, state, options))
        {
          part->emplace(krys::move(*value));
          return true;
        }
        // Nothing promised a value if there's only a space before it.
        return TSeparator == ValueSeparator::Space;
      }
      else
      {
        if (hasSeparator)
        {
          part = css::Parse<TPart>(tokens, state, options);
        }
        return part.has_value();
      }
    }
  };

  template <ValueSeparator TSeparator, typename T>
  struct Parse<Separated<TSeparator, Coalescing<T>>>
  {
    KRYS_NODISCARD Maybe<Separated<TSeparator, Coalescing<T>>>
      operator()(TokenRange &tokens, PropertyParserState &state, const NumberParsingOptions &options) noexcept
    {
      constexpr size_t Size = std::tuple_size_v<T>;
      static_assert(Size == 2uz || Size == 4uz);

      auto rangeCopy = tokens;
      std::array<Maybe<std::tuple_element_t<0uz, T>>, Size> parts;
      for (size_t i = 0uz; i < Size && (i == 0uz || detail::ConsumeSeparator(rangeCopy, TSeparator)); ++i)
      {
        parts[i] = css::Parse<std::tuple_element_t<0uz, T>>(rangeCopy, state, options);
        if (!parts[i])
        {
          if (TSeparator == ValueSeparator::Space && i > 0uz)
          {
            break;
          }
          return null;
        }
      }

      for (size_t i = 1uz; i < Size; ++i)
      {
        if (!parts[i])
        {
          parts[i] = parts[i == 3uz ? 1uz : 0uz];
        }
      }

      tokens = rangeCopy;
      return [&]<size_t... I>(std::index_sequence<I...>)
      {
        return Separated<TSeparator, Coalescing<T>> {krys::move(*parts[I])...};
      }(std::make_index_sequence<Size> {});
    }
  };
}
