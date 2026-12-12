#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'block-ellipsis'> = none | auto | <string>
  // https://drafts.csswg.org/css-overflow-4/#propdef-block-ellipsis
  using BlockEllipsis = Variant<keywords::None, keywords::Auto, CSSOMStringAtom>;
}
