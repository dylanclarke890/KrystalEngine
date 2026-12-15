#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'field-sizing'> = fixed | content
  /// @see https://drafts.csswg.org/css-forms-1/#propdef-field-sizing
  // FIXME: Support css-forms-1's slider-orientation.
  struct FieldSizing : OneOf<keywords::Fixed, keywords::Content>
  {
    using OneOf::OneOf;
  };
}
