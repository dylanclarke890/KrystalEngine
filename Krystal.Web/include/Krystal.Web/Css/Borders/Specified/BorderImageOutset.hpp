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
  // <border-image-outset-value> = <length [0,∞]> | <number [0,∞]>
  /// @note The number is before the length so that 0 is parsed as one.
  using BorderImageOutsetValue = Variant<Number<NonNegative>, Length<NonNegative>>;

  // <'border-image-outset'> = [ <length [0,∞]> | <number [0,∞]> ]{1,4}
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-outset
  /// @brief Also `mask-border-outset`'s value.
  struct BorderImageOutset
  {
    SpaceSeparated<Coalescing<RectEdges<BorderImageOutsetValue>>> Values;

    KRYS_NODISCARD bool operator==(const BorderImageOutset &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BorderImageOutset, Values);
}

namespace krys::web::css
{
  // Instantiated in BorderImageOutset.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::BorderImageOutset>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::BorderImageOutset);
