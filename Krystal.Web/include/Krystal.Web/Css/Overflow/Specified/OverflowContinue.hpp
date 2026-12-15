#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'continue'> = auto | discard
  /// @see https://drafts.csswg.org/css-overflow-4/#propdef-continue
  // FIXME: Follow the draft's `normal | discard | collapse`, whose initial value is `normal`.
  struct OverflowContinue : OneOf<keywords::Auto, keywords::Discard>
  {
    using OneOf::OneOf;
  };
}
