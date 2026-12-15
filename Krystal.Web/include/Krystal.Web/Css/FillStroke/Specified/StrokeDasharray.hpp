#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/Internals/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'stroke-dasharray'> = none | <dasharray>
  /// @grammar <dasharray> = [ [ <length-percentage [0,∞]> | <number [0,∞]> ]+ ]#
  /// Its values can be separated by commas, spaces or both.
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeDasharrayProperty
  struct StrokeDasharray : OneOf<keywords::None, CommaSeparated<SmallList<StrokeLength<NonNegative>, 0>>>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::StrokeDasharray>
  {
    KRYS_NODISCARD Maybe<specified::StrokeDasharray> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };
}
