#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumeric.hpp"

namespace krys::web::css::specified
{
  // <'scale'> = none | [ <number> | <percentage> ]{1,3}
  /// @brief In its shortest form: without a z of 1, or a y that's the same as the x.
  // https://drafts.csswg.org/css-transforms-2/#propdef-scale
  using Scale = Variant<keywords::None, ScaleFactor, SpaceSeparatedTuple<ScaleFactor, ScaleFactor>,
                        SpaceSeparatedTuple<ScaleFactor, ScaleFactor, ScaleFactor>>;
}

namespace krys::web::css
{
  // Instantiated in Scale.cpp.
  extern template struct SpecifiedType<specified::Scale>;
}
