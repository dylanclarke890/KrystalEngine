#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'scrollbar-gutter'> = auto | stable && both-edges?
  // https://drafts.csswg.org/css-overflow-3/#propdef-scrollbar-gutter
  struct ScrollbarGutter
  {
    Variant<keywords::Auto, keywords::Stable, SpaceSeparated<Tuple<keywords::Stable, keywords::BothEdges>>>
      Value;

    KRYS_NODISCARD bool operator==(const ScrollbarGutter &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ScrollbarGutter, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ScrollbarGutter>
  {
    KRYS_NODISCARD Maybe<specified::ScrollbarGutter> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ScrollbarGutter);
