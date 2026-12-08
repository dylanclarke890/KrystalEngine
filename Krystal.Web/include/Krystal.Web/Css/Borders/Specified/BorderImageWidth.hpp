#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  // <border-image-width-value> = <length-percentage [0,∞]> | <number [0,∞]> | auto
  /// @note The number is before the length so that 0 is parsed as one.
  using BorderImageWidthValue = Variant<keywords::Auto, Number<NonNegative>, LengthPercentage<NonNegative>>;

  // <'border-image-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-width
  /// @brief Also `mask-border-width`'s value.
  struct BorderImageWidth
  {
    SpaceSeparated<Coalescing<RectEdges<BorderImageWidthValue>>> Values;

    KRYS_NODISCARD bool operator==(const BorderImageWidth &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BorderImageWidth, Values);
}

namespace krys::web::css
{
  // Instantiated in BorderImageWidth.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::BorderImageWidth>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::BorderImageWidth);
