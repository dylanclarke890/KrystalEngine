#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether a table's cells share their borders (`collapse`) or each draws its own, apart
  /// (`separate`).
  // <'border-collapse'> = separate | collapse
  // https://drafts.csswg.org/css-tables-3/#propdef-border-collapse
  enum class BorderCollapse : bool
  {
    Separate,
    Collapse,
  };

  consteval BorderCollapse MaxEnumValue(BorderCollapse) noexcept
  {
    return BorderCollapse::Collapse;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::BorderCollapse
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Separate) CASE(Collapse)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
