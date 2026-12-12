#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief An alignment's `<overflow-position>`; `Default` when it has none.
  // https://drafts.csswg.org/css-align-3/#typedef-overflow-position
  enum class OverflowAlignment : uint8
  {
    Default,
    Unsafe,
    Safe,
  };

  consteval auto EnumKeywords(OverflowAlignment) noexcept
  {
    return KeywordTable<OverflowAlignment>({
      {OverflowAlignment::Default, KeywordId::Default},
      {OverflowAlignment::Unsafe, KeywordId::Unsafe},
      {OverflowAlignment::Safe, KeywordId::Safe},
    });
  }
}
