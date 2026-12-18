#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The side a box floats to.
  /// @see https://www.w3.org/TR/CSS22/visuren.html#float-position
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

  KRYS_NODISCARD constexpr Float InitialFloating() noexcept
  {
    return Float::None;
  }
}
