#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scrollbar-gutter'> = auto | stable && both-edges?
  /// @see https://drafts.csswg.org/css-overflow-3/#propdef-scrollbar-gutter
  struct ScrollbarGutter
      : OneOf<keywords::Auto, keywords::Stable, SpaceSeparated<Tuple<keywords::Stable, keywords::BothEdges>>>
  {
    using OneOf::OneOf;
  };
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
