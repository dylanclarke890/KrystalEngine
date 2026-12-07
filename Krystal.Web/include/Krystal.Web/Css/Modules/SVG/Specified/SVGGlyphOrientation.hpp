#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'glyph-orientation-horizontal'> = <angle>
  // https://www.w3.org/TR/SVG11/text.html#GlyphOrientationHorizontalProperty
  using SVGGlyphOrientationHorizontal = Angle<>;

  // <'glyph-orientation-vertical'> = auto | <angle>
  // https://www.w3.org/TR/SVG11/text.html#GlyphOrientationVerticalProperty
  using SVGGlyphOrientationVertical = PrimitiveNumericOrKeyword<Angle<>, keywords::Auto>;
}

namespace krys::web::css
{
  // Instantiated in SVGGlyphOrientation.cpp.
  extern template struct SpecifiedType<specified::SVGGlyphOrientationHorizontal>;
  extern template struct SpecifiedType<specified::SVGGlyphOrientationVertical>;
}
