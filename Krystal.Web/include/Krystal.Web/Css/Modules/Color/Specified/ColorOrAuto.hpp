#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // auto | <color>
  /// @brief `accent-color`'s and `caret-color`'s value.
  using ColorOrAuto = Variant<keywords::Auto, Color>;
}

namespace krys::web::css
{
  // Instantiated in ColorOrAuto.cpp.
  extern template struct SpecifiedType<specified::ColorOrAuto>;
}
