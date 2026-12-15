#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'break-inside'> = auto | avoid | avoid-page | avoid-column | avoid-region
  /// @see https://drafts.csswg.org/css-break-4/#propdef-break-inside
  // FIXME: Take `avoid-region`.
  struct BreakInside : OneOf<keywords::Auto, keywords::Avoid, keywords::AvoidColumn, keywords::AvoidPage>
  {
    using OneOf::OneOf;
  };
}
