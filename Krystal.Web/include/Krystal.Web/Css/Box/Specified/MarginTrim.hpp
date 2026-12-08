#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief `block || inline`.
  struct MarginTrimAxes
  {
    Maybe<keywords::Block> Block;
    Maybe<keywords::Inline> Inline;

    KRYS_NODISCARD bool operator==(const MarginTrimAxes &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const MarginTrimAxes &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Block;
    }
    else if constexpr (I == 1)
    {
      return value.Inline;
    }
  }

  /// @brief `block-start || inline-start || block-end || inline-end`: both of an axis are its axis keyword.
  struct MarginTrimSides
  {
    Maybe<keywords::BlockStart> BlockStart;
    Maybe<keywords::InlineStart> InlineStart;
    Maybe<keywords::BlockEnd> BlockEnd;
    Maybe<keywords::InlineEnd> InlineEnd;

    KRYS_NODISCARD bool operator==(const MarginTrimSides &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const MarginTrimSides &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.BlockStart;
    }
    else if constexpr (I == 1)
    {
      return value.InlineStart;
    }
    else if constexpr (I == 2)
    {
      return value.BlockEnd;
    }
    else if constexpr (I == 3)
    {
      return value.InlineEnd;
    }
  }

  // <'margin-trim'> = none | [ block || inline ] | [ block-start || inline-start || block-end || inline-end ]
  // https://drafts.csswg.org/css-box-4/#margin-trim
  struct MarginTrim
  {
    Variant<keywords::None, MarginTrimAxes, MarginTrimSides> Value;

    KRYS_NODISCARD bool operator==(const MarginTrim &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(MarginTrim, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::MarginTrimAxes> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Serialise<specified::MarginTrimSides> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in MarginTrim.cpp.
  extern template struct SpecifiedType<specified::MarginTrim>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::MarginTrimAxes, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::MarginTrimSides, 4)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::MarginTrim);
