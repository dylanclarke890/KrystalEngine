#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  // auto | <string>
  /// @brief `hyphenate-character`'s and `-internal-locale`'s value.
  using StringOrAuto = Variant<keywords::Auto, CSSOMStringAtom>;
}
