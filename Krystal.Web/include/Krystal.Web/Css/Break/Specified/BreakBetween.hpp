#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'break-before'>/<'break-after'> = auto | avoid | always | all | avoid-page | page | left | right | recto
  // | verso | avoid-column | column | avoid-region | region
  // https://drafts.csswg.org/css-break-3/#propdef-break-before
  struct BreakBetween
      : OneOf<keywords::Auto, keywords::Avoid, keywords::AvoidColumn, keywords::AvoidPage, keywords::Column,
              keywords::Page, keywords::Left, keywords::Right, keywords::Recto, keywords::Verso>
  {
    using OneOf::OneOf;
  };
}
