#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'resize'> = none | both | horizontal | vertical | block | inline
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-resize
  struct Resize : OneOf<keywords::None, keywords::Both, keywords::Horizontal, keywords::Vertical,
                        keywords::Block, keywords::Inline, keywords::InternalTextareaAuto>
  {
    using OneOf::OneOf;
  };
}
