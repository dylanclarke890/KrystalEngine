#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether a table sizes its columns from all its cells (`auto`) or from its first row (`fixed`).
  // <'table-layout'> = auto | fixed
  // https://drafts.csswg.org/css-tables-3/#propdef-table-layout
  enum class TableLayout : bool
  {
    Auto,
    Fixed,
  };

  consteval TableLayout MaxEnumValue(TableLayout) noexcept
  {
    return TableLayout::Fixed;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::TableLayout
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Auto) CASE(Fixed)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
