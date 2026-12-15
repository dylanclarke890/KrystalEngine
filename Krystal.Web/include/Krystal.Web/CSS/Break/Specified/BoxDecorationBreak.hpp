#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'box-decoration-break'> = slice | clone
  /// @see https://drafts.csswg.org/css-break-4/#propdef-box-decoration-break
  struct BoxDecorationBreak : OneOf<keywords::Slice, keywords::Clone>
  {
    using OneOf::OneOf;
  };
}
