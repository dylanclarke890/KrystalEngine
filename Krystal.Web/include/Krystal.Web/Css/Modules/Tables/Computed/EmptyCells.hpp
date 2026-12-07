#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an empty cell draws its borders and background, when the table's borders are separate.
  // <'empty-cells'> = show | hide
  // https://drafts.csswg.org/css-tables-3/#propdef-empty-cells
  enum class EmptyCells : bool
  {
    Show,
    Hide,
  };

  consteval EmptyCells MaxEnumValue(EmptyCells) noexcept
  {
    return EmptyCells::Hide;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::EmptyCells
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Show) CASE(Hide)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
