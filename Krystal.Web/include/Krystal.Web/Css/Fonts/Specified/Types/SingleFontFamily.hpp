#pragma once

#include "Krystal.Web/Css/Fonts/Specified/Types/FontFamilyName.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <font-family-name> | <generic-family>
  /// @grammar <generic-family> = <generic-font-script-specific> | <generic-font-complete> | <generic-font-incomplete>
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-family
  // FIXME: Take the incomplete generic families (ui-serif, ui-sans-serif, ui-monospace and ui-rounded) and
  // the script-specific ones (generic(fangsong), generic(kai), generic(khmer-mul) and generic(nastaliq)).
  struct SingleFontFamily : OneOf<keywords::Serif, keywords::SansSerif, keywords::Cursive, keywords::Fantasy,
                                  keywords::Monospace, keywords::SystemUi, keywords::Math, FontFamilyName>
  {
    using OneOf::OneOf;
  };
}
