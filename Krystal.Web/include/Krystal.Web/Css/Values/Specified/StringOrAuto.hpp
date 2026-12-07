#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // auto | <string>
  /// @brief `hyphenate-character`'s and `-internal-locale`'s value.
  using StringOrAuto = Variant<keywords::Auto, CSSOMStringAtom>;
}

namespace krys::web::css
{
  // Instantiated in StringOrAuto.cpp.
  extern template struct SpecifiedType<specified::StringOrAuto>;
}
