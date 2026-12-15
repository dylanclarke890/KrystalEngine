#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-align'> = start | end | left | right | center | <string> | justify | match-parent | justify-all
  /// @see https://drafts.csswg.org/css-text-4/#propdef-text-align
  // FIXME: Support <string> and justify-all, and text-align as the shorthand of text-align-all and
  // text-align-last. The -internal-* keywords are non-standard, for the user agent style sheet.
  struct TextAlign : OneOf<keywords::Start, keywords::End, keywords::Left, keywords::Right, keywords::Center,
                           keywords::Justify, keywords::MatchParent, keywords::InternalLeft,
                           keywords::InternalRight, keywords::InternalCenter, keywords::InternalThCenter>
  {
    using OneOf::OneOf;
  };
}
