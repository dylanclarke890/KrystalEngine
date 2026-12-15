#pragma once

#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Specified/Attr.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief One of an `<alt-text>`'s values.
  // <alt-text> = [ <string> | <counter> | <attr()> ]+
  // https://drafts.csswg.org/css-content-3/#typedef-alt-text
  // FIXME: Take <counter>.
  struct AltTextItem : OneOf<CSSOMString, AttrFunction>
  {
    using OneOf::OneOf;
  };
}
