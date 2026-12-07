#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Which side of its table a caption goes on.
  // <'caption-side'> = top | bottom
  // https://drafts.csswg.org/css-tables-3/#propdef-caption-side
  enum class CaptionSide : uint8
  {
    Top,
    Bottom,
  };

  consteval CaptionSide MaxEnumValue(CaptionSide) noexcept
  {
    return CaptionSide::Bottom;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::CaptionSide
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Top) CASE(Bottom)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
