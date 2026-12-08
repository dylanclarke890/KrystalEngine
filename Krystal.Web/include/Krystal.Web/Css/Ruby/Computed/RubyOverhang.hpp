#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether ruby annotations may overlap the text next to their base.
  // <'ruby-overhang'> = auto | none
  // https://www.w3.org/TR/css-ruby-1/#propdef-ruby-overhang
  enum class RubyOverhang : bool
  {
    Auto,
    None,
  };

  consteval RubyOverhang MaxEnumValue(RubyOverhang) noexcept
  {
    return RubyOverhang::None;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::RubyOverhang
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Auto) CASE(None)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
