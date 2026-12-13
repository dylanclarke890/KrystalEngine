#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-anchor'> = start | middle | end
  // https://svgwg.org/svg2-draft/text.html#TextAnchorProperty
  struct TextAnchor : OneOf<keywords::Start, keywords::Middle, keywords::End>
  {
    using OneOf::OneOf;
  };
}
