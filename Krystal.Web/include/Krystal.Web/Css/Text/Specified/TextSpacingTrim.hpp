#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-spacing-trim'> = space-all | trim-all | auto
  /// @see https://drafts.csswg.org/css-text-4/#propdef-text-spacing-trim
  // FIXME: Take all of `<spacing-trim> | auto`, where <spacing-trim> = `[ trim-start | space-start |
  // space-first ] || [ trim-adjacent | space-adjacent ] || [ trim-end | space-end | allow-end ] |
  // normal | trim-both | space-all | trim-all`; and support the text-spacing shorthand and
  // line-padding.
  struct TextSpacingTrim : OneOf<keywords::SpaceAll, keywords::TrimAll, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
