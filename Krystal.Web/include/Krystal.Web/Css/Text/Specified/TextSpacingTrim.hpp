#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'text-spacing-trim'> = space-all | trim-all | auto
  // https://drafts.csswg.org/css-text-4/#propdef-text-spacing-trim
  using TextSpacingTrim = Variant<keywords::SpaceAll, keywords::TrimAll, keywords::Auto>;
}
