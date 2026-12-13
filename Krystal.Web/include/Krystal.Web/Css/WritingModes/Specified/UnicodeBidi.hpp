#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'unicode-bidi'> = normal | embed | isolate | bidi-override | isolate-override | plaintext
  // https://www.w3.org/TR/css-writing-modes-3/#propdef-unicode-bidi
  struct UnicodeBidi : OneOf<keywords::Normal, keywords::Embed, keywords::Isolate, keywords::BidiOverride,
                             keywords::IsolateOverride, keywords::Plaintext>
  {
    using OneOf::OneOf;
  };
}
