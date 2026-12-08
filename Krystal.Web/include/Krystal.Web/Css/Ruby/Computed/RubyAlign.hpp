#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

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

  consteval auto EnumKeywords(RubyAlign) noexcept
  {
    return KeywordTable<RubyAlign>({
      {RubyAlign::Start, ValueId::Start},
      {RubyAlign::Center, ValueId::Center},
      {RubyAlign::SpaceBetween, ValueId::SpaceBetween},
      {RubyAlign::SpaceAround, ValueId::SpaceAround},
    });
  }
}
