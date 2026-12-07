#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'block-ellipsis'> = none | auto | <string>
  // https://drafts.csswg.org/css-overflow-4/#propdef-block-ellipsis
  using BlockEllipsis = Variant<keywords::None, keywords::Auto, CSSOMStringAtom>;
}

namespace krys::web::css
{
  // Instantiated in BlockEllipsis.cpp.
  extern template struct SpecifiedType<specified::BlockEllipsis>;
}
