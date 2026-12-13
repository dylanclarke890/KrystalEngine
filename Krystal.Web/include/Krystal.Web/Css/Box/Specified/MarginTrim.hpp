#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `block || inline`.
  struct MarginTrimAxes : AnyOf<keywords::Block, keywords::Inline>
  {
    using AnyOf::AnyOf;
  };

  /// @brief `block-start || inline-start || block-end || inline-end`.
  struct MarginTrimSides
      : AnyOf<keywords::BlockStart, keywords::InlineStart, keywords::BlockEnd, keywords::InlineEnd>
  {
    using AnyOf::AnyOf;
  };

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
  struct Parse<specified::MarginTrim>
  {
    KRYS_NODISCARD Maybe<specified::MarginTrim> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::MarginTrim);
