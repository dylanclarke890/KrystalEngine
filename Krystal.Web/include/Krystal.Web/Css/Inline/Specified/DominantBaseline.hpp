#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'dominant-baseline'> = auto | text-bottom | alphabetic | ideographic | middle | central | mathematical | hanging | text-top
  /// @see https://drafts.csswg.org/css-inline-3/#propdef-dominant-baseline
  struct DominantBaseline : OneOf<keywords::Auto, keywords::Ideographic, keywords::Alphabetic,
                                  keywords::Hanging, keywords::Mathematical, keywords::Central,
                                  keywords::Middle, keywords::TextBottom, keywords::TextTop>
  {
    using OneOf::OneOf;
  };
}
