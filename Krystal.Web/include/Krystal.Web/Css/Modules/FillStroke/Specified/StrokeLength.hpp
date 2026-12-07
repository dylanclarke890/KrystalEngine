#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  /// @brief `<length-percentage> | <number>` in range @p R, where a number is in pixels.
  template <Range R>
  using StrokeLength = NumericVariant<LengthPercentage<R>, Number<R>>;

  // <'stroke-width'> = <length-percentage [0,∞]> | <number [0,∞]>
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-width
  using StrokeWidth = StrokeLength<NonNegative>;

  // <'stroke-dashoffset'> = <length-percentage> | <number>
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-dashoffset
  using StrokeDashoffset = StrokeLength<All>;

  // <'stroke-dasharray'> = none | [ [ <length-percentage [0,∞]> | <number [0,∞]> ]+ ]#
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-dasharray
  using StrokeDasharray = Variant<keywords::None, CommaSeparatedList<StrokeLength<NonNegative>>>;
}

namespace krys::web::css
{
  // Instantiated in StrokeLength.cpp.
  extern template struct SpecifiedType<specified::StrokeWidth>;
  extern template struct SpecifiedType<specified::StrokeDashoffset>;
  extern template struct SpecifiedType<specified::StrokeDasharray>;
}
