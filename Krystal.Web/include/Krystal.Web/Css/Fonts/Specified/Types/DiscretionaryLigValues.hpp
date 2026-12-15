#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <discretionary-lig-values> = [ discretionary-ligatures | no-discretionary-ligatures ]
  struct DiscretionaryLigValues : OneOf<keywords::DiscretionaryLigatures, keywords::NoDiscretionaryLigatures>
  {
    using OneOf::OneOf;
  };
}
