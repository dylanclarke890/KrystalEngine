#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an element's width and height size its content box or its border box.
  // <'box-sizing'> = content-box | border-box
  // https://drafts.csswg.org/css-sizing-3/#propdef-box-sizing
  enum class BoxSizing : bool
  {
    ContentBox,
    BorderBox,
  };

  consteval BoxSizing MaxEnumValue(BoxSizing) noexcept
  {
    return BoxSizing::BorderBox;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::BoxSizing
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(BorderBox) CASE(ContentBox)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
