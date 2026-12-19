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
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/ValueSeparator.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include <cstddef>
#include <tuple>
#include <utility>

namespace krys::web::css::detail
{
  /// @return Whether @p separator was next. A space always is, as the tokens skip whitespace.
  KRYS_NODISCARD bool ConsumeSeparator(TokenRange &tokens, ValueSeparator separator) noexcept;
}

namespace krys::web::css::traits
{
  /// @brief Parses every part of a @p T in turn, with @p TSeparator between them. Those that are a `Maybe`
  /// can be missing, along with the separator before them. A type whose grammar is its members in order, or
  /// that wraps a single value, derives its trait from it:
  ///
  /// template <>
  /// struct Parse<specified::X> : ParseParts<specified::X>
  /// {
  /// };
  ///
  /// `Separated` does it for containers.
  template <typename T, ValueSeparator TSeparator = ValueSeparator::Space>
  struct ParseParts
  {
    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &options) noexcept
    {
      return ParseAll(tokens, state, options, std::make_index_sequence<PartCount<T>> {});
    }

  private:
    template <size_t... I>
    KRYS_NODISCARD static Maybe<T> ParseAll(TokenRange &tokens, PropertyParserState &state,
                                            const NumberParsingOptions &options,
                                            std::index_sequence<I...>) noexcept
    {
      auto rangeCopy = tokens;
      AggregateTuple<Maybe<remove_cvref_t<PartType<I, T>>>...> parts;
      if (!(ParsePart(get<I>(parts), rangeCopy, state, options, I == 0uz) && ...))
      {
        return null;
      }

      tokens = rangeCopy;
      return T {krys::move(*get<I>(parts))...};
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
        if (auto value = css::Parse<OptionalValueType<TPart>>(tokens, state, options))
        {
          *part = TPart {krys::move(*value)};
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

  /// @brief Parses a @p TKeyword, which isn't part of the value, and then the parts of a @p T.
  template <typename T, typename TKeyword>
  struct ParseAfterKeyword
  {
    KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                       const NumberParsingOptions &options) noexcept
    {
      auto rangeCopy = tokens;
      if (!css::Parse<TKeyword>(rangeCopy, state, options))
      {
        return null;
      }

      auto value = ParseParts<T> {}(rangeCopy, state, options);
      if (value)
      {
        tokens = rangeCopy;
      }
      return value;
    }
  };
}
