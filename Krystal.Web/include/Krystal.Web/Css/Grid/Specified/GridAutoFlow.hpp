#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ row | column ] || dense`.
  struct GridAutoFlowKeywords
  {
    Maybe<Variant<keywords::Row, keywords::Column>> Direction;
    Maybe<keywords::Dense> Dense;

    KRYS_NODISCARD bool operator==(const GridAutoFlowKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const GridAutoFlowKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Direction;
    }
    else if constexpr (I == 1)
    {
      return value.Dense;
    }
  }

  // <'grid-auto-flow'> = normal | [ [ row | column ] || dense ]
  // https://drafts.csswg.org/css-grid-3/#grid-auto-flow-property
  struct GridAutoFlow
  {
    Variant<keywords::Normal, GridAutoFlowKeywords> Value;

    KRYS_NODISCARD bool operator==(const GridAutoFlow &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(GridAutoFlow, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::GridAutoFlowKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in GridAutoFlow.cpp.
  extern template struct SpecifiedType<specified::GridAutoFlow>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::GridAutoFlowKeywords, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::GridAutoFlow);
