#pragma once

#include "Krystal.Web/Css/Transforms/Specified/Types/TransformList.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'transform'> = none | <transform-list>
  /// @see https://drafts.csswg.org/css-transforms-1/#propdef-transform
  struct Transform : OneOf<keywords::None, TransformList>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Transform>
  {
    KRYS_NODISCARD Maybe<specified::Transform> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };
}
