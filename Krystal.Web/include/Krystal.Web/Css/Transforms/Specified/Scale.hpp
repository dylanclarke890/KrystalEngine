#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // <'scale'> = none | [ <number> | <percentage> ]{1,3}
  /// @brief In its shortest form: without a z of 1, or a y that's the same as the x.
  // https://drafts.csswg.org/css-transforms-2/#propdef-scale
  using Scale = Variant<keywords::None, ScaleFactor, SpaceSeparated<std::tuple<ScaleFactor, ScaleFactor>>,
                        SpaceSeparated<std::tuple<ScaleFactor, ScaleFactor, ScaleFactor>>>;
}
