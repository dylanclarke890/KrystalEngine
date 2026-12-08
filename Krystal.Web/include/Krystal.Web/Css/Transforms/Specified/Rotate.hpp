#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // <'rotate'> = none | <angle> | [ x | y | z | <number>{3} ] && <angle>
  /// @brief In its shortest form: a rotation around `z` is the angle alone, and around one axis is its
  /// keyword.
  // https://drafts.csswg.org/css-transforms-2/#propdef-rotate
  using Rotate = Variant<keywords::None, Angle<>, SpaceSeparated<std::tuple<keywords::X, Angle<>>>,
                         SpaceSeparated<std::tuple<keywords::Y, Angle<>>>,
                         SpaceSeparated<std::tuple<Number<>, Number<>, Number<>, Angle<>>>>;
}

namespace krys::web::css
{
  // Instantiated in Rotate.cpp.
  extern template struct SpecifiedType<specified::Rotate>;
}
