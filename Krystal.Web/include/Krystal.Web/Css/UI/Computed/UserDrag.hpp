#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether the user can drag an element.
  // <'-internal-user-drag'> = auto | none | element
  enum class UserDrag : uint8
  {
    Auto,
    None,
    Element,
  };

  consteval UserDrag MaxEnumValue(UserDrag) noexcept
  {
    return UserDrag::Element;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::UserDrag
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Auto) CASE(None) CASE(Element)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
