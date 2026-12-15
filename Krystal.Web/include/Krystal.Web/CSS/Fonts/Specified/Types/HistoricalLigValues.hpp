#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <historical-lig-values> = [ historical-ligatures | no-historical-ligatures ]
  struct HistoricalLigValues : OneOf<keywords::HistoricalLigatures, keywords::NoHistoricalLigatures>
  {
    using OneOf::OneOf;
  };
}
