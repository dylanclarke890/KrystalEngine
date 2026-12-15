#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-decoration-style'> = solid | double | dotted | dashed | wavy
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-style
  struct TextDecorationStyle
      : OneOf<keywords::Solid, keywords::Double, keywords::Dotted, keywords::Dashed, keywords::Wavy>
  {
    using OneOf::OneOf;
  };
}
