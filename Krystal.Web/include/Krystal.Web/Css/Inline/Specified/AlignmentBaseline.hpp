#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'alignment-baseline'> = baseline | text-bottom | alphabetic | ideographic | middle | central | mathematical | hanging | text-top
  /// @see https://drafts.csswg.org/css-inline-3/#propdef-alignment-baseline
  struct AlignmentBaseline : OneOf<keywords::Baseline, keywords::TextTop, keywords::Middle, keywords::Central,
                                   keywords::TextBottom, keywords::Ideographic, keywords::Alphabetic,
                                   keywords::Hanging, keywords::Mathematical>
  {
    using OneOf::OneOf;
  };
}
