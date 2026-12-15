#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'unicode-bidi'> = normal | embed | isolate | bidi-override | isolate-override | plaintext
  /// @see https://drafts.csswg.org/css-writing-modes-4/#propdef-unicode-bidi
  struct UnicodeBidi : OneOf<keywords::Normal, keywords::Embed, keywords::Isolate, keywords::BidiOverride,
                             keywords::IsolateOverride, keywords::Plaintext>
  {
    using OneOf::OneOf;
  };
}
