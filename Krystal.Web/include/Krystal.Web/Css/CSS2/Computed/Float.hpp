#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief The side a box floats to.
  // <'float'> = none | left | right | inline-start | inline-end
  // https://www.w3.org/TR/CSS22/visuren.html#float-position
  enum class Float : uint8
  {
    None,
    Left,
    Right,
    InlineStart,
    InlineEnd,
  };

  consteval Float MaxEnumValue(Float) noexcept
  {
    return Float::InlineEnd;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::Float
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(None) CASE(Left) CASE(Right) CASE(InlineStart) CASE(InlineEnd)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
