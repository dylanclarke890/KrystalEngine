#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::computed
{
  /// @brief Where `legacy` aligns the children that inherit it.
  // [ left | right | center ]
  // https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
  enum class LegacyPosition : uint8
  {
    Left,
    Right,
    Center,
  };

  consteval LegacyPosition MaxEnumValue(LegacyPosition) noexcept
  {
    return LegacyPosition::Center;
  }

  consteval auto EnumKeywords(LegacyPosition) noexcept
  {
    return KeywordTable<LegacyPosition>({
      {LegacyPosition::Left, KeywordId::Left},
      {LegacyPosition::Right, KeywordId::Right},
      {LegacyPosition::Center, KeywordId::Center},
    });
  }
}
