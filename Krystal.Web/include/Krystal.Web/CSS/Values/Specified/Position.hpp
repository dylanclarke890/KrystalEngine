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
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Types/FourComponentPositionHorizontal.hpp"
#include "Krystal.Web/CSS/Values/Specified/Types/FourComponentPositionVertical.hpp"
#include "Krystal.Web/CSS/Values/Specified/Types/PositionFour.hpp"
#include "Krystal.Web/CSS/Values/Specified/Types/PositionTwo.hpp"
#include "Krystal.Web/CSS/Values/Specified/Types/TwoComponentPositionHorizontal.hpp"
#include "Krystal.Web/CSS/Values/Specified/Types/TwoComponentPositionVertical.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"
#include <utility>

namespace krys::web::css::specified
{
  /// @brief A position, such as `left 10px top`, in the form it was written in.
  /// @grammar <position> = <position-one> | <position-two> | <position-four>
  /// @see https://drafts.csswg.org/css-values-5/#typedef-position
  // FIXME: css-values-5 also takes block-start, block-end, inline-start and inline-end, and pairs of start,
  // center and end.
  struct Position : OneOf<PositionTwo, PositionFour>
  {
    using OneOf::OneOf;
  };

  namespace detail
  {
    /// @brief One axis of a position: a keyword, an offset from its start edge, or an edge and the offset
    /// from it. It's held as its keyword and its offset, so it takes no more room than the offset, and
    /// visited as a
    /// @p TTwoComponent or a @p TFourComponent.
    template <typename TKeyword, typename TTwoComponent, typename TFourComponent>
    struct PositionAxis
    {
      Maybe<TKeyword> Keyword;
      Markable<LengthPercentage<>> Offset;

      explicit PositionAxis(const TTwoComponent &component) noexcept
      {
        krys::SwitchOn(
          component, [&](const LengthPercentage<> &offset) { Offset = offset; },
          [&](auto keyword) { Keyword = TKeyword {keyword}; });
      }

      explicit PositionAxis(const TFourComponent &component) noexcept
          : Keyword {krys::SwitchOn(component.template Get<0>(), [](auto edge) { return TKeyword {edge}; })},
            Offset {component.template Get<1>()}
      {
      }

      template <typename... F>
      KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
      {
        auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
        if (!Keyword)
        {
          return visitor(TTwoComponent {*Offset});
        }
        return krys::SwitchOn(*Keyword,
                              [&](auto keyword)
                              {
                                using Edge = typename TFourComponent::Edge;
                                if constexpr (requires { Edge {keyword}; })
                                {
                                  if (Offset)
                                  {
                                    return visitor(TFourComponent {Edge {keyword}, *Offset});
                                  }
                                }
                                return visitor(TTwoComponent {keyword});
                              });
      }

      KRYS_NODISCARD bool operator==(const PositionAxis &) const noexcept = default;
    };
  }

  /// @brief The horizontal half of a position, as `background-position-x` takes it.
  /// @grammar [ center | [ [ left | right | x-start | x-end ]? <length-percentage>? ]! ]
  /// @see https://drafts.csswg.org/css-backgrounds-4/#propdef-background-position-x
  struct PositionX
      : detail::PositionAxis<
          OneOf<keywords::Left, keywords::Right, keywords::Center, keywords::XStart, keywords::XEnd>,
          TwoComponentPositionHorizontal, FourComponentPositionHorizontal>
  {
    using PositionAxis::PositionAxis;
  };

  /// @brief The vertical half of a position, as `background-position-y` takes it.
  /// @grammar [ center | [ [ top | bottom | y-start | y-end ]? <length-percentage>? ]! ]
  /// @see https://drafts.csswg.org/css-backgrounds-4/#propdef-background-position-y
  struct PositionY
      : detail::PositionAxis<
          OneOf<keywords::Top, keywords::Bottom, keywords::Center, keywords::YStart, keywords::YEnd>,
          TwoComponentPositionVertical, FourComponentPositionVertical>
  {
    using PositionAxis::PositionAxis;
  };

  /// @brief Whether `position` is `center center` (or `50% 50%`) in its two-component form.
  KRYS_NODISCARD bool IsCenterPosition(const Position &position) noexcept;

  /// @brief Splits a position into its horizontal and vertical halves.
  KRYS_NODISCARD krys::Pair<PositionX, PositionY> Split(const Position &position) noexcept;
}

namespace krys::web::css::traits
{
  /// @brief As the two- or four-component form it's visited as.
  template <>
  struct Shape<specified::PositionX> : VariantShape
  {
  };

  /// @brief As the two- or four-component form it's visited as.
  template <>
  struct Shape<specified::PositionY> : VariantShape
  {
  };

  template <>
  struct Parse<specified::Position>
  {
    KRYS_NODISCARD Maybe<specified::Position> operator()(TokenRange &, PropertyParserState &,
                                                         const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::PositionX>
  {
    KRYS_NODISCARD Maybe<specified::PositionX> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::PositionY>
  {
    KRYS_NODISCARD Maybe<specified::PositionY> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };
}
