#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Borders/Specified/Types/BorderImageRepeatRule.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @brief Also `mask-border-repeat`'s value: the horizontal rule, then the vertical one.
  /// @grammar <'border-image-repeat'> = [ stretch | repeat | round | space ]{1,2}
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-repeat
  struct BorderImageRepeat
  {
    SpaceSeparated<Coalescing<WidthAndHeight<BorderImageRepeatRule>>> Values;

    KRYS_NODISCARD bool operator==(const BorderImageRepeat &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  /// @brief As its values.
  template <>
  struct Shape<specified::BorderImageRepeat> : TupleShape<&specified::BorderImageRepeat::Values>
  {
  };

  template <>
  struct Parse<specified::BorderImageRepeat> : ParseParts<specified::BorderImageRepeat>
  {
  };
}
