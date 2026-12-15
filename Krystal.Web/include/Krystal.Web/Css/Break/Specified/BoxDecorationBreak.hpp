#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'box-decoration-break'> = slice | clone
  /// @see https://drafts.csswg.org/css-break-4/#propdef-box-decoration-break
  struct BoxDecorationBreak : OneOf<keywords::Slice, keywords::Clone>
  {
    using OneOf::OneOf;
  };
}
