#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an element in the top layer is rendered there.
  // <'overlay'> = none | auto
  // https://drafts.csswg.org/css-position-4/#overlay
  enum class Overlay : bool
  {
    None,
    Auto,
  };

  consteval Overlay MaxEnumValue(Overlay) noexcept
  {
    return Overlay::Auto;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::Overlay
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(None) CASE(Auto)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
