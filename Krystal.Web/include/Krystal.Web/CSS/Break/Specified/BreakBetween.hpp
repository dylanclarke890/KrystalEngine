#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'break-before'>/<'break-after'> = auto | avoid | always | all | avoid-page | page | left | right | recto | verso | avoid-column | column | avoid-region | region
  /// @see https://drafts.csswg.org/css-break-4/#propdef-break-before
  // FIXME: Take `always`, `all`, `region` and `avoid-region`.
  struct BreakBetween
      : OneOf<keywords::Auto, keywords::Avoid, keywords::AvoidColumn, keywords::AvoidPage, keywords::Column,
              keywords::Page, keywords::Left, keywords::Right, keywords::Recto, keywords::Verso>
  {
    using OneOf::OneOf;
  };
}
