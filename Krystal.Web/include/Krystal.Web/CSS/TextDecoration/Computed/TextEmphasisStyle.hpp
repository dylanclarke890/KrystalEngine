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
#include "Krystal.Web/CSS/TextDecoration/Specified/TextEmphasisStyle.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css::computed
{
  /// @brief Whether emphasis marks are filled.
  /// @see https://drafts.csswg.org/css-text-decor-4/#text-emphasis-style-property
  enum class TextEmphasisFill : bool
  {
    Filled,
    Open,
  };

  consteval auto EnumKeywords(TextEmphasisFill) noexcept
  {
    return KeywordTable<TextEmphasisFill>({
      {TextEmphasisFill::Filled, KeywordId::Filled},
      {TextEmphasisFill::Open, KeywordId::Open},
    });
  }

  /// @brief The shape of emphasis marks.
  enum class TextEmphasisMark : uint8
  {
    Dot,
    Circle,
    DoubleCircle,
    Triangle,
    Sesame,
  };

  consteval auto EnumKeywords(TextEmphasisMark) noexcept
  {
    return KeywordTable<TextEmphasisMark>({
      {TextEmphasisMark::Dot, KeywordId::Dot},
      {TextEmphasisMark::Circle, KeywordId::Circle},
      {TextEmphasisMark::DoubleCircle, KeywordId::DoubleCircle},
      {TextEmphasisMark::Triangle, KeywordId::Triangle},
      {TextEmphasisMark::Sesame, KeywordId::Sesame},
    });
  }

  /// @see https://drafts.csswg.org/css-text-decor/#propdef-text-emphasis-style
  struct TextEmphasisStyle
  {
    struct Shape
    {
      TextEmphasisFill Fill {TextEmphasisFill::Filled};
      TextEmphasisMark Mark;

      template <typename... F>
      decltype(auto) SwitchOn(F &&...f) const noexcept
      {
        auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

        if (Fill == TextEmphasisFill::Filled)
        {
          return visitor(Mark);
        }
        return visitor(css::CreateSpaceSeparated(Fill, Mark));
      }

      KRYS_NODISCARD bool operator==(const Shape &) const noexcept = default;
    };

    Variant<keywords::None, Shape, CSSOMStringAtom> Value;

    TextEmphasisStyle(keywords::None keyword) noexcept : Value {keyword}
    {
    }

    TextEmphasisStyle(Shape shape) noexcept : Value {shape}
    {
    }

    TextEmphasisStyle(CSSOMStringAtom &&customMark) noexcept : Value {krys::move(customMark)}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return HoldsAlternative<keywords::None>(Value);
    }

    // CSSOMString representation of the mark.
    KRYS_NODISCARD CSSOMStringAtom MarkString() const noexcept;

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(Value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const TextEmphasisStyle &) const noexcept = default;
  };

  KRYS_NODISCARD inline TextEmphasisStyle InitialTextEmphasisStyle() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::TextEmphasisStyle>
  {
    KRYS_NODISCARD computed::TextEmphasisStyle operator()(const specified::TextEmphasisStyle &,
                                                          const ComputationContext &) noexcept;
  };

  template <>
  struct Shape<computed::TextEmphasisStyle::Shape> : VariantShape
  {
  };

  template <>
  struct Shape<computed::TextEmphasisStyle> : VariantShape
  {
  };
}
