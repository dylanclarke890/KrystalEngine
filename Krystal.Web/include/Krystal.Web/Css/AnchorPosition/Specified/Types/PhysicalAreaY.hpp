#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for the vertical axis.
  struct PhysicalAreaY : OneOf<keywords::Top, keywords::Center, keywords::Bottom, keywords::SpanTop,
                               keywords::SpanBottom, keywords::YStart, keywords::YEnd, keywords::SpanYStart,
                               keywords::SpanYEnd, keywords::SelfYStart, keywords::SelfYEnd,
                               keywords::SpanSelfYStart, keywords::SpanSelfYEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };
}
