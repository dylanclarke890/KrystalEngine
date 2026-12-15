#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::computed::detail
{
  /// @brief How the computed alignment types fit which alternative they are, and their position if it's
  /// positioned, in 4 bits: the positions first, then the other alternatives in order. @p TKind's first
  /// enumerator is `Positioned`.
  template <IsEnum TKind, IsEnum TPosition>
  struct AlignmentEncoding
  {
    constexpr static uint8 PositionCount = ToUnderlying(MaxEnumValue(TPosition {})) + 1;
    static_assert(ToUnderlying(TKind::Positioned) == 0);
    static_assert(PositionCount + ToUnderlying(MaxEnumValue(TKind {})) <= 16, "It doesn't fit in 4 bits");

    KRYS_NODISCARD constexpr static uint8 Encode(TPosition position) noexcept
    {
      return ToUnderlying(position);
    }

    /// @brief @p kind, which isn't `Positioned`.
    KRYS_NODISCARD constexpr static uint8 Encode(TKind kind) noexcept
    {
      return static_cast<uint8>(PositionCount + ToUnderlying(kind) - 1);
    }

    KRYS_NODISCARD constexpr static TKind KindOf(uint8 value) noexcept
    {
      return value < PositionCount ? TKind::Positioned : static_cast<TKind>(value - PositionCount + 1);
    }

    KRYS_NODISCARD constexpr static Maybe<TPosition> PositionOf(uint8 value) noexcept
    {
      if (value < PositionCount)
      {
        return static_cast<TPosition>(value);
      }
      return null;
    }
  };

  /// @brief An optional enumerator in a modifier field: 0 for none, otherwise 1 more than it.
  template <IsEnum T>
  KRYS_NODISCARD constexpr uint8 EncodeOptional(Maybe<T> value) noexcept
  {
    return value ? static_cast<uint8>(ToUnderlying(*value) + 1) : uint8 {0};
  }

  template <IsEnum T>
  KRYS_NODISCARD constexpr Maybe<T> DecodeOptional(uint8 value) noexcept
  {
    if (!value)
    {
      return null;
    }
    return static_cast<T>(value - 1);
  }

  /// @brief Whether @p C is one of @p T's keywords.
  template <typename T, KeywordId C>
  constexpr inline bool IsKeywordOf = FromKeywordId<T>(C).has_value();
}
