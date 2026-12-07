#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Which container queries an element answers: none (`normal`), its size, or its inline size.
  // <'container-type'> = normal | size | inline-size
  // https://drafts.csswg.org/css-contain-3/#propdef-container-type
  enum class ContainerType : uint8
  {
    Normal,
    Size,
    InlineSize,
  };

  consteval ContainerType MaxEnumValue(ContainerType) noexcept
  {
    return ContainerType::InlineSize;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::ContainerType
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Normal) CASE(Size) CASE(InlineSize)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
