#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief An edge of `rect()`.
  /// @grammar <length> | auto
  /// @see https://drafts.csswg.org/css-masking-1/#funcdef-clip-rect
  using ClipEdge = Variant<keywords::Auto, Length<>>;
}
