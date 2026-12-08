#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an element has to create a stacking context.
  // <'isolation'> = auto | isolate
  // https://www.w3.org/TR/compositing-1/#isolation
  enum class Isolation : bool
  {
    Auto,
    Isolate,
  };

  consteval Isolation MaxEnumValue(Isolation) noexcept
  {
    return Isolation::Isolate;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::Isolation
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Auto) CASE(Isolate)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
