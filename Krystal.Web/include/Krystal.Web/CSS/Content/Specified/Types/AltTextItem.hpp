#pragma once

#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Specified/Attr.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief One of an `<alt-text>`'s values.
  /// @grammar <alt-text> = [ <string> | <counter> | <attr()> ]+
  /// @see https://drafts.csswg.org/css-content-3/#typedef-alt-text
  // FIXME: Take <counter>.
  struct AltTextItem : OneOf<CSSOMString, AttrFunction>
  {
    using OneOf::OneOf;
  };
}
