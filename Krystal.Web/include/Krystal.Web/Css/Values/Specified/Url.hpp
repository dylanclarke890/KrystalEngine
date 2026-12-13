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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Specified/UrlModifiers.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css
{
  struct ParserContext;
}

namespace krys::web::css::specified
{
  /// @brief A `<url>`: the URL as written, the URL resolved against the base URL, and its modifiers.
  // https://drafts.csswg.org/css-values-4/#url-value
  struct Url
  {
    CSSOMString Specified;
    net::Url Resolved;
    /// @brief `<url-modifier>*`: null when there are none.
    Maybe<UrlModifiers> Modifiers;

    /// @brief The absence of a URL (e.g. for `none`).
    KRYS_NODISCARD static Url None() noexcept
    {
      return {.Specified = {}, .Resolved = {}, .Modifiers = {}};
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      // `url("")` has an empty specified URL too, but always a non-null resolved URL.
      return Specified.empty() && Resolved.IsNull();
    }

    KRYS_NODISCARD bool operator==(const Url &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const Url &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Specified;
    }
    if constexpr (I == 1)
    {
      return value.Resolved;
    }
    if constexpr (I == 2)
    {
      return value.Modifiers;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Url>
  {
    KRYS_NODISCARD Maybe<specified::Url> operator()(TokenRange &, PropertyParserState &,
                                                    const NumberParsingOptions &) noexcept;
  };

  template <>
  struct CollectDependencies<net::Url>
  {
    constexpr void operator()(ComputedStyleDependencies &, const net::Url &) noexcept
    {
    }
  };

  template <>
  struct Serialise<specified::Url>
  {
    void operator()(StringBuilder &builder, const specified::Url &value) noexcept;
  };
}

namespace krys::web::css::parse_property
{
  enum class AllowedUrlModifier
  {
    CrossOrigin,
    Integrity,
    ReferrerPolicy,
  };

  consteval AllowedUrlModifier MaxEnumValue(AllowedUrlModifier) noexcept
  {
    return AllowedUrlModifier::ReferrerPolicy;
  }

  using AllowedUrlModifiers = EnumSet<AllowedUrlModifier>;

  /// @brief Parses a `<url>` that only has modifiers in @p allowed. `Parse<specified::Url>` doesn't allow
  /// any.
  KRYS_NODISCARD Maybe<specified::Url> ConsumeUrl(TokenRange &tokens, PropertyParserState &state,
                                                  AllowedUrlModifiers allowed) noexcept;
}

namespace krys::web::css::specified
{
  /// @brief Resolves `string` against the context's base URL. Empty and fragment-only URLs aren't resolved
  /// against the base URL, and nothing is resolved against a null or `about:blank` base URL.
  KRYS_NODISCARD Maybe<Url> CompleteUrl(const CSSOMString &string, const ParserContext &context) noexcept;

  /// @brief Parses the specified URL as an absolute URL if it wasn't resolved against a base URL.
  KRYS_NODISCARD Url Resolve(Url &&url) noexcept;

  KRYS_NODISCARD bool MayDependOnBaseUrl(const Url &url) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct MayDependOnBaseUrlIn<specified::Url>
  {
    KRYS_NODISCARD bool operator()(const specified::Url &url) const noexcept
    {
      return specified::MayDependOnBaseUrl(url);
    }
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::Url, 3)
