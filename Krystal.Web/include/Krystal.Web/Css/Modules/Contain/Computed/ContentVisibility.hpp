#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an element renders its contents: always, only when they're relevant to the user, or
  /// never.
  // <'content-visibility'> = visible | auto | hidden
  // https://drafts.csswg.org/css-contain-2/#propdef-content-visibility
  enum class ContentVisibility : uint8
  {
    Visible,
    Auto,
    Hidden,
  };

  consteval ContentVisibility MaxEnumValue(ContentVisibility) noexcept
  {
    return ContentVisibility::Hidden;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::ContentVisibility
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Visible) CASE(Auto) CASE(Hidden)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
