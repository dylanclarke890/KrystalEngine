#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::computed
{
  /// @brief What to do when the aligned box is bigger than its container: align it as asked (`unsafe`), or
  /// keep its start in view (`safe`).
  // <overflow-position> = unsafe | safe
  // https://drafts.csswg.org/css-align/#typedef-overflow-position
  enum class OverflowPosition : uint8
  {
    Unsafe,
    Safe,
  };

  consteval OverflowPosition MaxEnumValue(OverflowPosition) noexcept
  {
    return OverflowPosition::Safe;
  }

  consteval auto EnumKeywords(OverflowPosition) noexcept
  {
    return KeywordTable<OverflowPosition>({
      {OverflowPosition::Unsafe, KeywordId::Unsafe},
      {OverflowPosition::Safe, KeywordId::Safe},
    });
  }
}
