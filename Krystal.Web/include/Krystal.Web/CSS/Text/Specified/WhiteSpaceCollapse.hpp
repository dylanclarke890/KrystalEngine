#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'white-space-collapse'> = collapse | discard | preserve | preserve-breaks | preserve-spaces | break-spaces
  /// @see https://drafts.csswg.org/css-text-4/#propdef-white-space-collapse
  // FIXME: Support discard; and white-space-trim, `none | discard-before ||
  // discard-after || discard-inner`, with its place in the white-space shorthand.
  struct WhiteSpaceCollapse : OneOf<keywords::Collapse, keywords::Preserve, keywords::PreserveBreaks,
                                    keywords::PreserveSpaces, keywords::BreakSpaces>
  {
    using OneOf::OneOf;
  };
}
