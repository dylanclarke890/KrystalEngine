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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/ToSpecified.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css
{
  class ComputedStyle;
  class StyleBuilderState;
}

namespace krys::web
{
  class Document;
}

namespace krys::web::css::computed
{
  /// @brief A computed `<url>`: the resolved URL and its modifiers.
  struct Url
  {
    net::Url Resolved;
    Maybe<specified::UrlModifiers> Modifiers;

    KRYS_NODISCARD bool operator==(const Url &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const Url &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Resolved;
    }
    if constexpr (I == 1)
    {
      return value.Modifiers;
    }
  }
}

namespace krys::web::css
{
  /// @brief Special conversion function for use by filters and font-face code.
  KRYS_NODISCARD computed::Url ToComputedUrl(const specified::Url &, const Document &) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct ToSpecified<specified::Url>
  {
    KRYS_NODISCARD specified::Url operator()(const computed::Url &) noexcept;
  };

  template <>
  struct ToComputed<computed::Url>
  {
    KRYS_NODISCARD computed::Url operator()(const specified::Url &, const StyleBuilderState &) noexcept;
  };

  template <>
  struct Serialise<computed::Url>
  {
    void operator()(StringBuilder &, const computed::Url &, const ComputedStyle &) noexcept;
  };
}

namespace krys
{
  template <>
  struct MarkableTraits<web::css::computed::Url>
  {
    KRYS_NODISCARD static bool IsEmptyValue(const web::css::computed::Url &value) noexcept
    {
      return value.Resolved.IsNull();
    }

    KRYS_NODISCARD static web::css::computed::Url EmptyValue() noexcept
    {
      return {.Resolved = {}, .Modifiers = {}};
    }
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Url, 2)
