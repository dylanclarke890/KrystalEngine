#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Which sides of a box earlier floats may not be next to.
  // <'clear'> = none | left | right | inline-start | inline-end | both
  // https://www.w3.org/TR/CSS22/visuren.html#propdef-clear
  enum class Clear : uint8
  {
    None,
    Left,
    Right,
    InlineStart,
    InlineEnd,
    Both,
  };

  consteval Clear MaxEnumValue(Clear) noexcept
  {
    return Clear::Both;
  }

  consteval auto EnumKeywords(Clear) noexcept
  {
    return KeywordTable<Clear>({
      {Clear::None, ValueId::None},
      {Clear::Left, ValueId::Left},
      {Clear::Right, ValueId::Right},
      {Clear::InlineStart, ValueId::InlineStart},
      {Clear::InlineEnd, ValueId::InlineEnd},
      {Clear::Both, ValueId::Both},
    });
  }
}
