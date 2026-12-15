#pragma once

#include "Krystal.Web/CSS/Content/Specified/Types/CounterFunction.hpp"
#include "Krystal.Web/CSS/Content/Specified/Types/CountersFunction.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Attr.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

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
