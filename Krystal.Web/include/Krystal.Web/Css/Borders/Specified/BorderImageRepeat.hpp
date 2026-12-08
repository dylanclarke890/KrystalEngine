#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // stretch | repeat | round | space
  using BorderImageRepeatRule =
    Variant<keywords::Stretch, keywords::Repeat, keywords::Round, keywords::Space>;

  // <'border-image-repeat'> = [ stretch | repeat | round | space ]{1,2}
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-repeat
  /// @brief Also `mask-border-repeat`'s value: the horizontal rule, then the vertical one.
  struct BorderImageRepeat
  {
    SpaceSeparated<Coalescing<WidthAndHeight<BorderImageRepeatRule>>> Values;

    KRYS_NODISCARD bool operator==(const BorderImageRepeat &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BorderImageRepeat, Values);
}

namespace krys::web::css
{
  // Instantiated in BorderImageRepeat.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::BorderImageRepeat>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::BorderImageRepeat);
