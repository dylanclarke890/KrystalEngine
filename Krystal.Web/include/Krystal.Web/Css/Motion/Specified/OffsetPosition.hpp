#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'offset-position'> = normal | auto | <position>
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-position
  struct OffsetPosition : OneOf<keywords::Normal, keywords::Auto, Position>
  {
    using OneOf::OneOf;
  };
}
