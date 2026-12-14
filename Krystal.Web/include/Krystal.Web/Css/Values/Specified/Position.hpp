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
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // MARK: Two Component Types

  struct TwoComponentPositionHorizontal : OneOf<keywords::Left, keywords::Right, keywords::Center,
                                                keywords::XStart, keywords::XEnd, LengthPercentage<>>
  {
    using OneOf::OneOf;
  };

  struct TwoComponentPositionVertical : OneOf<keywords::Top, keywords::Bottom, keywords::Center,
                                              keywords::YStart, keywords::YEnd, LengthPercentage<>>
  {
    using OneOf::OneOf;
  };

  // MARK: Three Component Types

  struct ThreeComponentPositionHorizontal
      : OneOf<keywords::Left, keywords::Right, keywords::Center, keywords::XStart, keywords::XEnd>
  {
    using OneOf::OneOf;
  };

  struct ThreeComponentPositionVertical
      : OneOf<keywords::Top, keywords::Bottom, keywords::Center, keywords::YStart, keywords::YEnd>
  {
    using OneOf::OneOf;
  };

  // MARK: Four Component Types

  /// @brief An edge and the offset from it, such as `left 10px`.
  // [ left | right | x-start | x-end ] <length-percentage>
  struct FourComponentPositionHorizontal
      : Sequence<OneOf<keywords::Left, keywords::Right, keywords::XStart, keywords::XEnd>, LengthPercentage<>>
  {
    using Edge = OneOf<keywords::Left, keywords::Right, keywords::XStart, keywords::XEnd>;

    using Sequence::Sequence;
  };

  /// @brief An edge and the offset from it, such as `top 10px`.
  // [ top | bottom | y-start | y-end ] <length-percentage>
  struct FourComponentPositionVertical
      : Sequence<OneOf<keywords::Top, keywords::Bottom, keywords::YStart, keywords::YEnd>, LengthPercentage<>>
  {
    using Edge = OneOf<keywords::Top, keywords::Bottom, keywords::YStart, keywords::YEnd>;

    using Sequence::Sequence;
  };

  using TwoComponentPositionHorizontalVertical =
    SpaceSeparated<Pair<TwoComponentPositionHorizontal, TwoComponentPositionVertical>>;

  using ThreeComponentPositionHorizontalVerticalLengthFirst =
    SpaceSeparated<Pair<FourComponentPositionHorizontal, ThreeComponentPositionVertical>>;
  using ThreeComponentPositionHorizontalVerticalLengthSecond =
    SpaceSeparated<Pair<ThreeComponentPositionHorizontal, FourComponentPositionVertical>>;

  using FourComponentPositionHorizontalVertical =
    SpaceSeparated<Pair<FourComponentPositionHorizontal, FourComponentPositionVertical>>;

  /// @brief A `<position>`, e.g. `left 10px top`, in the two-, three- or four-component form it was written
  /// in.
  struct Position
      : OneOf<TwoComponentPositionHorizontalVertical, ThreeComponentPositionHorizontalVerticalLengthFirst,
              ThreeComponentPositionHorizontalVerticalLengthSecond, FourComponentPositionHorizontalVertical>
  {
    using OneOf::OneOf;
  };

  // <bg-position> = <position> | <position-three>
  // https://drafts.csswg.org/css-backgrounds-3/#typedef-bg-position
  /// @brief A position that can have an offset from only one of its edges, such as `left 10px top`.
  struct BackgroundPosition : Position
  {
    using Position::Position;

    explicit BackgroundPosition(Position position) noexcept : Position {krys::move(position)}
    {
    }
  };

  /// @brief The horizontal half of a `<position>` (e.g. `background-position-x`).
  struct PositionX : OneOf<TwoComponentPositionHorizontal, FourComponentPositionHorizontal>
  {
    using OneOf::OneOf;
  };

  /// @brief The vertical half of a `<position>` (e.g. `background-position-y`).
  struct PositionY : OneOf<TwoComponentPositionVertical, FourComponentPositionVertical>
  {
    using OneOf::OneOf;
  };

  /// @brief Whether `position` is `center center` (or `50% 50%`) in its two-component form.
  KRYS_NODISCARD bool IsCenterPosition(const Position &position) noexcept;

  /// @brief Splits a position into its horizontal and vertical halves.
  KRYS_NODISCARD krys::Pair<PositionX, PositionY> Split(Position position) noexcept;
}

namespace krys::web::css::traits
{
  /// @brief `<position-one> | <position-two>`. A part left out is `center`.
  template <>
  struct Parse<specified::TwoComponentPositionHorizontalVertical>
  {
    KRYS_NODISCARD Maybe<specified::TwoComponentPositionHorizontalVertical>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::PositionY>
  {
    KRYS_NODISCARD Maybe<specified::PositionY> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::PositionX>
  {
    KRYS_NODISCARD Maybe<specified::PositionX> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::Position>
  {
    KRYS_NODISCARD Maybe<specified::Position> operator()(TokenRange &, PropertyParserState &,
                                                         const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::BackgroundPosition>
  {
    KRYS_NODISCARD Maybe<specified::BackgroundPosition> operator()(TokenRange &, PropertyParserState &,
                                                                   const NumberParsingOptions &) noexcept;
  };
}
