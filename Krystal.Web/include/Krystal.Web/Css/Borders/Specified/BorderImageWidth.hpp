#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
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

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::BorderImageWidth>
  {
    KRYS_NODISCARD Maybe<specified::BorderImageWidth> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::BorderImageWidth);
