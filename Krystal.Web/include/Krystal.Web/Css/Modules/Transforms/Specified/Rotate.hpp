#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"

namespace krys::web::css::specified
{
  // <'rotate'> = none | <angle> | [ x | y | z | <number>{3} ] && <angle>
  /// @brief In its shortest form: a rotation around `z` is the angle alone, and around one axis is its
  /// keyword.
  // https://drafts.csswg.org/css-transforms-2/#propdef-rotate
  using Rotate = Variant<keywords::None, Angle<>, SpaceSeparatedTuple<keywords::X, Angle<>>,
                         SpaceSeparatedTuple<keywords::Y, Angle<>>,
                         SpaceSeparatedTuple<Number<>, Number<>, Number<>, Angle<>>>;
}

namespace krys::web::css
{
  // Instantiated in Rotate.cpp.
  extern template struct SpecifiedType<specified::Rotate>;
}
