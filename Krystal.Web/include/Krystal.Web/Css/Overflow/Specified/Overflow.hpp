#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief As `overflow-x`, `overflow-y`, `overflow-inline` and `overflow-block` take it.
  // <'overflow-x'> = visible | hidden | clip | scroll | auto | overlay
  // https://drafts.csswg.org/css-overflow-3/#propdef-overflow-x
  using Overflow = Variant<keywords::Visible, keywords::Hidden, keywords::Clip, keywords::Scroll,
                           keywords::Auto, keywords::Overlay>;
}
