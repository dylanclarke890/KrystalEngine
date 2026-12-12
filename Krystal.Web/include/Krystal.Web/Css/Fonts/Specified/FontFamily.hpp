#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFamilyName.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  // <single-font-family> = <family-name> | <generic-family>
  // FIXME: Add the other generic families: ui-serif, ui-sans-serif, ui-monospace, ui-rounded and generic().
  using SingleFontFamily = Variant<keywords::Serif, keywords::SansSerif, keywords::Cursive, keywords::Fantasy,
                                   keywords::Monospace, keywords::SystemUi, keywords::Math, FontFamilyName>;

  // <'font-family'> = [ <family-name> | <generic-family> ]#
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-family
  using FontFamily = CommaSeparated<SmallList<SingleFontFamily, 0>>;
}
