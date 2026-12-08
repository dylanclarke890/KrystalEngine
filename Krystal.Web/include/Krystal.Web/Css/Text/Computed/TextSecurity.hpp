#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether text is drawn as discs, as in password fields.
  // <'-internal-text-security'> = none | disc
  enum class TextSecurity : bool
  {
    None,
    Disc,
  };

  consteval TextSecurity MaxEnumValue(TextSecurity) noexcept
  {
    return TextSecurity::Disc;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::TextSecurity
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(None) CASE(Disc)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
