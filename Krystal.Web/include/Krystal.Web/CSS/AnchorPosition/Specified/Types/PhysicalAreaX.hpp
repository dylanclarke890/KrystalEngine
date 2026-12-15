#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for the horizontal axis.
  struct PhysicalAreaX : OneOf<keywords::Left, keywords::Center, keywords::Right, keywords::SpanLeft,
                               keywords::SpanRight, keywords::XStart, keywords::XEnd, keywords::SpanXStart,
                               keywords::SpanXEnd, keywords::SelfXStart, keywords::SelfXEnd,
                               keywords::SpanSelfXStart, keywords::SpanSelfXEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };
}
