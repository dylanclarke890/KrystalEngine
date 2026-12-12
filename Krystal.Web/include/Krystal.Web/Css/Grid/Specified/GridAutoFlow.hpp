#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // [ row | column ]
  struct GridAutoFlowDirection : OneOf<keywords::Row, keywords::Column>
  {
    using OneOf::OneOf;
  };

  /// @brief `[ row | column ] || dense`.
  struct GridAutoFlowKeywords : AnyOf<GridAutoFlowDirection, keywords::Dense>
  {
    using AnyOf::AnyOf;
  };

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
  struct Parse<specified::GridAutoFlow> : ParseParts<specified::GridAutoFlow>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::GridAutoFlow);
