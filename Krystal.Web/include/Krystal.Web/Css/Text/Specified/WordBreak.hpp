#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'word-break'> = normal | break-all | keep-all | keep-hangul | manual | auto-phrase | break-word
  /// @see https://drafts.csswg.org/css-text-4/#propdef-word-break
  // FIXME: Support keep-hangul and manual.
  struct WordBreak : OneOf<keywords::Normal, keywords::BreakAll, keywords::KeepAll, keywords::BreakWord,
                           keywords::AutoPhrase>
  {
    using OneOf::OneOf;
  };
}
