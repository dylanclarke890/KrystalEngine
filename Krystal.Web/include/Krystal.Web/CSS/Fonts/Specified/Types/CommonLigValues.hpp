#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <common-lig-values> = [ common-ligatures | no-common-ligatures ]
  struct CommonLigValues : OneOf<keywords::CommonLigatures, keywords::NoCommonLigatures>
  {
    using OneOf::OneOf;
  };
}
