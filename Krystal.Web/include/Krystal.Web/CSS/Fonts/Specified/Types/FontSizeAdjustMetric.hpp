#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ ex-height | cap-height | ch-width | ic-width | ic-height ]
  struct FontSizeAdjustMetric : OneOf<keywords::ExHeight, keywords::CapHeight, keywords::ChWidth,
                                      keywords::IcWidth, keywords::IcHeight>
  {
    using OneOf::OneOf;
  };
}
