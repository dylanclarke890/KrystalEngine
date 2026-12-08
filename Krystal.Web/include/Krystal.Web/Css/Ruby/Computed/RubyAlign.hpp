#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief How ruby content is distributed when it does not fill its box.
  // <'ruby-align'> = start | center | space-between | space-around
  // https://www.w3.org/TR/css-ruby-1/#propdef-ruby-align
  enum class RubyAlign : uint8
  {
    Start,
    Center,
    SpaceBetween,
    SpaceAround,
  };

  consteval RubyAlign MaxEnumValue(RubyAlign) noexcept
  {
    return RubyAlign::SpaceAround;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::RubyAlign
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Start) CASE(Center) CASE(SpaceBetween) CASE(SpaceAround)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
