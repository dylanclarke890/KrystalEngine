#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // [ auto | reverse ]
  struct OffsetRotateModifier : OneOf<keywords::Auto, keywords::Reverse>
  {
    using OneOf::OneOf;
  };

  // <'offset-rotate'> = [ auto | reverse ] || <angle>
  // https://drafts.csswg.org/motion-1/#propdef-offset-rotate
  struct OffsetRotate : AnyOf<OffsetRotateModifier, Angle<>>
  {
    using AnyOf::AnyOf;
  };
}
