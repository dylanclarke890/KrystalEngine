#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Which sides of a box earlier floats may not be next to.
  // <'clear'> = none | left | right | inline-start | inline-end | both
  // https://www.w3.org/TR/CSS22/visuren.html#propdef-clear
  enum class Clear : uint8
  {
    None,
    Left,
    Right,
    InlineStart,
    InlineEnd,
    Both,
  };

  consteval Clear MaxEnumValue(Clear) noexcept
  {
    return Clear::Both;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::Clear
#define KRYS_MAPPING_FOR_EACH(CASE)                                                                          \
  CASE(None) CASE(Left) CASE(Right) CASE(InlineStart) CASE(InlineEnd) CASE(Both)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
