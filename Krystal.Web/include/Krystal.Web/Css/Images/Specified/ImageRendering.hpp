#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'image-rendering'> = auto | smooth | high-quality | pixelated | crisp-edges
  // https://drafts.csswg.org/css-images-3/#propdef-image-rendering
  struct ImageRendering : OneOf<keywords::Auto, keywords::OptimizeSpeed, keywords::OptimizeQuality,
                                keywords::CrispEdges, keywords::Pixelated>
  {
    using OneOf::OneOf;
  };
}
