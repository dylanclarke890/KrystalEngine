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
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  enum class KeywordId : uint16;

  /// @brief The keyword @p C, as a type. Each has an alias in `keywords`.
  template <KeywordId C>
  struct Keyword
  {
    constexpr static auto Value = C;

    KRYS_NODISCARD constexpr bool operator==(const Keyword &) const noexcept = default;

    KRYS_NODISCARD constexpr bool operator==(KeywordId other) const noexcept
    {
      return Value == other;
    }
  };

  namespace detail
  {
    /// @return Whether the next token was @p keyword, which a `-internal-` keyword only is in a user agent
    /// style sheet.
    KRYS_NODISCARD bool ConsumeKeyword(TokenRange &tokens, KeywordId keyword,
                                       const PropertyParserState &state) noexcept;

    void SerialiseKeyword(StringBuilder &builder, KeywordId keyword) noexcept;
  }
}

namespace krys::web::css::traits
{
  template <KeywordId C>
  struct Parse<Keyword<C>>
  {
    KRYS_NODISCARD Maybe<Keyword<C>> operator()(TokenRange &tokens, PropertyParserState &state,
                                                const NumberParsingOptions &) noexcept
    {
      return detail::ConsumeKeyword(tokens, C, state) ? Maybe<Keyword<C>> {Keyword<C> {}} : null;
    }
  };

  template <KeywordId C>
  struct Serialise<Keyword<C>>
  {
    void operator()(StringBuilder &builder, const Keyword<C> &) noexcept
    {
      detail::SerialiseKeyword(builder, C);
    }
  };

  template <KeywordId C>
  struct CollectDependencies<Keyword<C>>
  {
    constexpr void operator()(ComputedStyleDependencies &, const Keyword<C> &) noexcept
    {
    }
  };

  template <KeywordId C>
  struct Blend<Keyword<C>>
  {
    KRYS_NODISCARD Keyword<C> operator()(Keyword<C>, Keyword<C>, const BlendingContext &) noexcept
    {
      return {};
    }
  };
}
