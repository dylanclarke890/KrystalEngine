#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::specified
{
  // <'inherits'> = true | false
  // https://drafts.css-houdini.org/css-properties-values-api/#inherits-descriptor
  using PropertyInherits = Variant<keywords::True, keywords::False>;
}
