#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'column-fill'> = auto | balance | balance-all
  /// @see https://drafts.csswg.org/css-multicol-1/#propdef-column-fill
  // FIXME: Take `balance-all`.
  struct ColumnFill : OneOf<keywords::Balance, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
