#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'break-inside'> = auto | avoid | avoid-page | avoid-column | avoid-region
  // https://drafts.csswg.org/css-break-3/#propdef-break-inside
  struct BreakInside : OneOf<keywords::Auto, keywords::Avoid, keywords::AvoidColumn, keywords::AvoidPage>
  {
    using OneOf::OneOf;
  };
}
