#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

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
