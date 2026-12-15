#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Borders/Specified/Types/BorderImageOutsetValue.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  /// @brief Also `mask-border-outset`'s value.
  /// @grammar <'border-image-outset'> = [ <length [0,∞]> | <number [0,∞]> ]{1,4}
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-outset
  struct BorderImageOutset
  {
    SpaceSeparated<Coalescing<RectEdges<BorderImageOutsetValue>>> Values;

    KRYS_NODISCARD bool operator==(const BorderImageOutset &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  /// @brief As its values.
  template <>
  struct Shape<specified::BorderImageOutset> : TupleShape<&specified::BorderImageOutset::Values>
  {
  };

  template <>
  struct Parse<specified::BorderImageOutset> : ParseParts<specified::BorderImageOutset>
  {
  };
}
