#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::used
{
  /// @brief A used alignment's `<overflow-position>`; `Default` when it has none.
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
