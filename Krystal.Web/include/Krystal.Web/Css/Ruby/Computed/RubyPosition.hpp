#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Which side of its base a ruby annotation is on.
  // <'ruby-position'> = over | under | inter-character
  // https://drafts.csswg.org/css-ruby-1/#rubypos
  enum class RubyPosition : uint8
  {
    Over,
    Under,
    InterCharacter,
  };

  consteval RubyPosition MaxEnumValue(RubyPosition) noexcept
  {
    return RubyPosition::InterCharacter;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::RubyPosition
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(Over) CASE(Under) CASE(InterCharacter)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
