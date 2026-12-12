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
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // MARK: Two Component Types

  struct TwoComponentPositionHorizontal
  {
    Variant<keywords::Left, keywords::Right, keywords::Center, keywords::XStart, keywords::XEnd,
            LengthPercentage<>>
      Offset;

    KRYS_NODISCARD bool operator==(const TwoComponentPositionHorizontal &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(TwoComponentPositionHorizontal, Offset)

  struct TwoComponentPositionVertical
  {
    Variant<keywords::Top, keywords::Bottom, keywords::Center, keywords::YStart, keywords::YEnd,
            LengthPercentage<>>
      Offset;

    KRYS_NODISCARD bool operator==(const TwoComponentPositionVertical &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(TwoComponentPositionVertical, Offset)

  // MARK: Three Component Types

  struct ThreeComponentPositionHorizontal
  {
    Variant<keywords::Left, keywords::Right, keywords::Center, keywords::XStart, keywords::XEnd> Offset;

    KRYS_NODISCARD bool operator==(const ThreeComponentPositionHorizontal &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(ThreeComponentPositionHorizontal, Offset)

  struct ThreeComponentPositionVertical
  {
    Variant<keywords::Top, keywords::Bottom, keywords::Center, keywords::YStart, keywords::YEnd> Offset;

    KRYS_NODISCARD bool operator==(const ThreeComponentPositionVertical &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(ThreeComponentPositionVertical, Offset)

  // MARK: Four Component Types

  struct FourComponentPositionHorizontal
  {
    SpaceSeparated<std::tuple<Variant<keywords::Left, keywords::Right, keywords::XStart, keywords::XEnd>,
                              LengthPercentage<>>>
      Offset;

    KRYS_NODISCARD bool operator==(const FourComponentPositionHorizontal &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(FourComponentPositionHorizontal, Offset)

  struct FourComponentPositionVertical
  {
    SpaceSeparated<std::tuple<Variant<keywords::Top, keywords::Bottom, keywords::YStart, keywords::YEnd>,
                              LengthPercentage<>>>
      Offset;

    KRYS_NODISCARD bool operator==(const FourComponentPositionVertical &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(FourComponentPositionVertical, Offset)

  using TwoComponentPositionHorizontalVertical =
    SpaceSeparated<std::tuple<TwoComponentPositionHorizontal, TwoComponentPositionVertical>>;

  using ThreeComponentPositionHorizontalVerticalLengthFirst =
    SpaceSeparated<std::tuple<FourComponentPositionHorizontal, ThreeComponentPositionVertical>>;
  using ThreeComponentPositionHorizontalVerticalLengthSecond =
    SpaceSeparated<std::tuple<ThreeComponentPositionHorizontal, FourComponentPositionVertical>>;

  using FourComponentPositionHorizontalVertical =
    SpaceSeparated<std::tuple<FourComponentPositionHorizontal, FourComponentPositionVertical>>;

  /// @brief A `<position>`, e.g. `left 10px top`, in the two-, three- or four-component form it was written
  /// in.
  struct Position
  {
    using Kind =
      Variant<TwoComponentPositionHorizontalVertical, ThreeComponentPositionHorizontalVerticalLengthFirst,
              ThreeComponentPositionHorizontalVerticalLengthSecond, FourComponentPositionHorizontalVertical>;

    template <typename T>
    requires(!SameType<remove_cvref_t<T>, Position> && Constructible<Kind, T>)
    Position(T &&value) noexcept : Value {std::forward<T>(value)}
    {
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(Value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const Position &) const noexcept = default;

    Kind Value;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(Position, Value)

  // <bg-position> = <position> | <position-three>
  // https://drafts.csswg.org/css-backgrounds-3/#typedef-bg-position
  /// @brief A position that can have an offset from only one of its edges, such as `left 10px top`.
  struct BackgroundPosition
  {
    Position Value;

    KRYS_NODISCARD bool operator==(const BackgroundPosition &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(BackgroundPosition, Value)

  /// @brief The horizontal half of a `<position>` (e.g. `background-position-x`).
  struct PositionX
  {
    using Kind = Variant<TwoComponentPositionHorizontal, FourComponentPositionHorizontal>;

    template <typename T>
    requires(!SameType<remove_cvref_t<T>, PositionX> && Constructible<Kind, T>)
    PositionX(T &&value) noexcept : Value {std::forward<T>(value)}
    {
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(Value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const PositionX &) const noexcept = default;

    Kind Value;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionX, Value)

  /// @brief The vertical half of a `<position>` (e.g. `background-position-y`).
  struct PositionY
  {
    using Kind = Variant<TwoComponentPositionVertical, FourComponentPositionVertical>;

    template <typename T>
    requires(!SameType<remove_cvref_t<T>, PositionY> && Constructible<Kind, T>)
    PositionY(T &&value) noexcept : Value {std::forward<T>(value)}
    {
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(Value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const PositionY &) const noexcept = default;

    Kind Value;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionY, Value)

  /// @brief Whether `position` is `center center` (or `50% 50%`) in its two-component form.
  KRYS_NODISCARD bool IsCenterPosition(const Position &position) noexcept;

  /// @brief Splits a position into its horizontal and vertical halves.
  KRYS_NODISCARD Pair<PositionX, PositionY> Split(Position position) noexcept;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::PositionX> = true;

  template <>
  constexpr inline bool IsListItem<specified::PositionY> = true;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TwoComponentPositionHorizontal>
      : ParseParts<specified::TwoComponentPositionHorizontal>
  {
  };

  template <>
  struct Parse<specified::TwoComponentPositionVertical> : ParseParts<specified::TwoComponentPositionVertical>
  {
  };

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

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TwoComponentPositionHorizontal, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TwoComponentPositionVertical, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ThreeComponentPositionHorizontal, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ThreeComponentPositionVertical, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FourComponentPositionHorizontal, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FourComponentPositionVertical, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::Position, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BackgroundPosition, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::PositionX, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::PositionY, 1)
