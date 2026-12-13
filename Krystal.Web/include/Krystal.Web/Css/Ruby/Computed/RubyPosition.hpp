#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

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

  consteval auto EnumKeywords(RubyPosition) noexcept
  {
    return KeywordTable<RubyPosition>({
      {RubyPosition::Over, KeywordId::Over},
      {RubyPosition::Under, KeywordId::Under},
      {RubyPosition::InterCharacter, KeywordId::InterCharacter},
    });
  }
}
