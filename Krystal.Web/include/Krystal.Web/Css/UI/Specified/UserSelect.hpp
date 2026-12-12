#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'user-select'> = auto | text | none | all
  // https://drafts.csswg.org/css-ui-4/#propdef-user-select
  using UserSelect = Variant<keywords::Auto, keywords::Text, keywords::None, keywords::All>;
}
