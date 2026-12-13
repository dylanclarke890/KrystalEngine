#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The side a box floats to.
  // <'float'> = none | left | right | inline-start | inline-end
  // https://www.w3.org/TR/CSS22/visuren.html#float-position
  enum class Float : uint8
  {
    None,
    Left,
    Right,
    InlineStart,
    InlineEnd,
  };

  consteval Float MaxEnumValue(Float) noexcept
  {
    return Float::InlineEnd;
  }

  consteval auto EnumKeywords(Float) noexcept
  {
    return KeywordTable<Float>({
      {Float::None, KeywordId::None},
      {Float::Left, KeywordId::Left},
      {Float::Right, KeywordId::Right},
      {Float::InlineStart, KeywordId::InlineStart},
      {Float::InlineEnd, KeywordId::InlineEnd},
    });
  }
}
