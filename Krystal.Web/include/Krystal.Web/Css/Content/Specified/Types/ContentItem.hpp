#pragma once

#include "Krystal.Web/Css/Content/Specified/Types/CounterFunction.hpp"
#include "Krystal.Web/Css/Content/Specified/Types/CountersFunction.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Attr.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief One of a `<content-list>`'s values.
  // <string> | <image> | <attr()> | contents | <quote> | <leader()> | <target> | <string()> | <content()> |
  // <counter> | <symbolic-glyph>
  /// @grammar <quote> = open-quote | close-quote | no-open-quote | no-close-quote
  /// @see https://drafts.csswg.org/css-content-3/#typedef-content-list
  // FIXME: Take `contents`, <leader()>, <target>, <string()>, <content()> and <symbolic-glyph>.
  struct ContentItem
      : OneOf<CSSOMString, AttrFunction, keywords::OpenQuote, keywords::CloseQuote, keywords::NoOpenQuote,
              keywords::NoCloseQuote, CounterFunction, CountersFunction, Image>
  {
    using OneOf::OneOf;
  };
}
