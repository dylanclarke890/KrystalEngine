#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scale'> = none | [ <number> | <percentage> ]{1,3}
  /// @brief In its shortest form: without a z of 1, or a y that's the same as the x.
  /// @see https://drafts.csswg.org/css-transforms-2/#propdef-scale
  struct Scale : OneOf<keywords::None, ScaleFactor, SpaceSeparated<AggregateTuple<ScaleFactor, ScaleFactor>>,
                       SpaceSeparated<AggregateTuple<ScaleFactor, ScaleFactor, ScaleFactor>>>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Scale>
  {
    KRYS_NODISCARD Maybe<specified::Scale> operator()(TokenRange &, PropertyParserState &,
                                                      const NumberParsingOptions &) noexcept;
  };
}
