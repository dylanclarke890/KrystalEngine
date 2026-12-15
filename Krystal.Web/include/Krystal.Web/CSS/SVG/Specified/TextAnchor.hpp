#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-anchor'> = start | middle | end
  /// @see https://svgwg.org/svg2-draft/text.html#TextAnchorProperty
  struct TextAnchor : OneOf<keywords::Start, keywords::Middle, keywords::End>
  {
    using OneOf::OneOf;
  };
}
