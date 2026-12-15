#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Types/PositionTwo.hpp"

namespace krys::web::css::specified
{
  // <'transform-origin'> = [ left | center | right | top | bottom | <length-percentage> ]
  //                      | [ left | center | right | <length-percentage> ]
  //                        [ top | center | bottom | <length-percentage> ] <length>?
  //                      | [ [ center | left | right ] && [ center | top | bottom ] ] <length>?
  // https://drafts.csswg.org/css-transforms-1/#propdef-transform-origin
  /// @brief A position of one or two values, and the depth when it's given.
  struct TransformOrigin : Sequence<PositionTwo, Maybe<Length<>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const PositionTwo &XY() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<Length<>> &Z() const noexcept
    {
      return Get<1>();
    }
  };
}
