#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridLineName.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridLineNumber.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridLineSpan.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // <grid-line> = auto | <custom-ident> | [ [ <integer [-∞,-1]> | <integer [1,∞]> ] && <custom-ident>? ] |
  //               [ span && [ <integer [1,∞]> || <custom-ident> ] ]
  // https://drafts.csswg.org/css-grid-2/#typedef-grid-row-start-grid-line
  struct GridLine : OneOf<keywords::Auto, GridLineName, GridLineNumber, GridLineSpan>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::GridLine>
  {
    KRYS_NODISCARD Maybe<specified::GridLine> operator()(TokenRange &, PropertyParserState &,
                                                         const NumberParsingOptions &) noexcept;
  };
}
