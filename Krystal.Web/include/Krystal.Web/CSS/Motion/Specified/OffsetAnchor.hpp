#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Position.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'offset-anchor'> = auto | <position>
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-anchor
  struct OffsetAnchor : OneOf<keywords::Auto, Position>
  {
    using OneOf::OneOf;
  };
}
