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
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  enum class KeywordId : uint16;

  /// @brief The keyword @p C, as a type. Each has an alias in `keywords`.
  template <KeywordId C>
  struct KeywordValueConstant
  {
    constexpr static auto Value = C;

    KRYS_NODISCARD constexpr bool operator==(const KeywordValueConstant &) const noexcept = default;

    KRYS_NODISCARD constexpr bool operator==(KeywordId other) const noexcept
    {
      return Value == other;
    }
  };

  namespace detail
  {
    /// @return Whether the next token was @p keyword.
    KRYS_NODISCARD bool ConsumeKeyword(TokenRange &tokens, KeywordId keyword) noexcept;

    void SerialiseKeyword(StringBuilder &builder, KeywordId keyword) noexcept;
  }
}

namespace krys::web::css::traits
{
  template <KeywordId C>
  struct Parse<KeywordValueConstant<C>>
  {
    KRYS_NODISCARD Maybe<KeywordValueConstant<C>> operator()(TokenRange &tokens, PropertyParserState &,
                                                             const NumberParsingOptions &) noexcept
    {
      return detail::ConsumeKeyword(tokens, C) ? Maybe<KeywordValueConstant<C>> {KeywordValueConstant<C> {}}
                                               : null;
    }
  };

  template <KeywordId C>
  struct Serialise<KeywordValueConstant<C>>
  {
    void operator()(StringBuilder &builder, const KeywordValueConstant<C> &) noexcept
    {
      detail::SerialiseKeyword(builder, C);
    }
  };

  template <KeywordId C>
  struct CollectDependencies<KeywordValueConstant<C>>
  {
    constexpr void operator()(ComputedStyleDependencies &, const KeywordValueConstant<C> &) noexcept
    {
    }
  };

  template <KeywordId C>
  struct Blend<KeywordValueConstant<C>>
  {
    KRYS_NODISCARD KeywordValueConstant<C> operator()(KeywordValueConstant<C>, KeywordValueConstant<C>,
                                                      const BlendingContext &) noexcept
    {
      return {};
    }
  };
}
