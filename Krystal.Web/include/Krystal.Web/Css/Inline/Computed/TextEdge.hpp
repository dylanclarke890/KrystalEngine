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

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::computed
{
  /// @brief The over edge of a `<text-edge>`.
  // https://drafts.csswg.org/css-inline-3/#typedef-text-edge
  enum class TextEdgeOver : uint8
  {
    Text,
    Ideographic,
    IdeographicInk,
    Cap,
    Ex,
  };

  consteval auto EnumKeywords(TextEdgeOver) noexcept
  {
    return KeywordTable<TextEdgeOver>({
      {TextEdgeOver::Text, KeywordId::Text},
      {TextEdgeOver::Ideographic, KeywordId::Ideographic},
      {TextEdgeOver::IdeographicInk, KeywordId::IdeographicInk},
      {TextEdgeOver::Cap, KeywordId::Cap},
      {TextEdgeOver::Ex, KeywordId::Ex},
    });
  }

  /// @brief The under edge of a `<text-edge>`.
  enum class TextEdgeUnder : uint8
  {
    Text,
    Ideographic,
    IdeographicInk,
    Alphabetic,
  };

  consteval auto EnumKeywords(TextEdgeUnder) noexcept
  {
    return KeywordTable<TextEdgeUnder>({
      {TextEdgeUnder::Text, KeywordId::Text},
      {TextEdgeUnder::Ideographic, KeywordId::Ideographic},
      {TextEdgeUnder::IdeographicInk, KeywordId::IdeographicInk},
      {TextEdgeUnder::Alphabetic, KeywordId::Alphabetic},
    });
  }

  // <text-edge> = [ text | cap | ex | ideographic | ideographic-ink ]
  //               [ text | alphabetic | ideographic | ideographic-ink ]?
  // https://drafts.csswg.org/css-inline-3/#typedef-text-edge

  struct TextEdgePair
  {
    TextEdgeOver Over;
    TextEdgeUnder Under;

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      switch (Over)
      {
        case TextEdgeOver::Text:
        case TextEdgeOver::Cap:
        case TextEdgeOver::Ex:
          if (Under == TextEdgeUnder::Text)
          {
            return visitor(Over);
          }
          break;
        case TextEdgeOver::Ideographic:
          if (Under == TextEdgeUnder::Ideographic)
          {
            return visitor(Over);
          }
          break;
        case TextEdgeOver::IdeographicInk:
          if (Under == TextEdgeUnder::IdeographicInk)
          {
            return visitor(Over);
          }
          break;
      }

      return visitor(css::CreateSpaceSeparated(Over, Under));
    }

    KRYS_NODISCARD constexpr bool operator==(const TextEdgePair &) const noexcept = default;
  };

  template <typename K>
  struct TextEdge
  {
    using Keyword = K;
    using Base = TextEdge<Keyword>;

    constexpr TextEdge(Keyword keyword) noexcept : _value {keyword}
    {
    }

    constexpr TextEdge(TextEdgeOver over, TextEdgeUnder under) noexcept : _value {TextEdgePair {over, under}}
    {
    }

    KRYS_NODISCARD constexpr bool IsKeyword() const noexcept
    {
      return HoldsAlternative<Keyword>();
    }

    KRYS_NODISCARD constexpr bool IsTextEdgePair() const noexcept
    {
      return HoldsAlternative<TextEdgePair>();
    }

    KRYS_NODISCARD constexpr Maybe<TextEdgePair> TryTextEdgePair() const noexcept
    {
      return IsTextEdgePair() ? Maybe(std::get<TextEdgePair>(_value)) : null;
    }

    template <typename U>
    KRYS_NODISCARD constexpr bool HoldsAlternative() const noexcept
    {
      return krys::HoldsAlternative<U>(_value);
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD constexpr bool operator==(const TextEdge<Keyword> &) const noexcept = default;

  protected:
    Variant<Keyword, TextEdgePair> _value;
  };

  // MARK: - Concepts

  template <typename T>
  concept TextEdgeDerived = krys::IsBaseOfTemplate<TextEdge, T> && VariantLike<T>;
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::TextEdgePair> : VariantShape
  {
  };
}
