#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief `anchors-valid || anchors-visible || no-overflow`.
  struct PositionVisibilityKeywords
  {
    Maybe<keywords::AnchorsValid> AnchorsValid;
    Maybe<keywords::AnchorsVisible> AnchorsVisible;
    Maybe<keywords::NoOverflow> NoOverflow;

    KRYS_NODISCARD bool operator==(const PositionVisibilityKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const PositionVisibilityKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.AnchorsValid;
    }
    else if constexpr (I == 1)
    {
      return value.AnchorsVisible;
    }
    else if constexpr (I == 2)
    {
      return value.NoOverflow;
    }
  }

  // <'position-visibility'> = always | [ anchors-valid || anchors-visible || no-overflow ]
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-visibility
  struct PositionVisibility
  {
    Variant<keywords::Always, PositionVisibilityKeywords> Value;

    KRYS_NODISCARD bool operator==(const PositionVisibility &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionVisibility, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::PositionVisibilityKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in PositionVisibility.cpp.
  extern template struct SpecifiedType<specified::PositionVisibility>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::PositionVisibilityKeywords, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PositionVisibility);
