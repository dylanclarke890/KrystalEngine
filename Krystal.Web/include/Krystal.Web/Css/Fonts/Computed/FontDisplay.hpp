#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief How a `@font-face`'s font is shown while it loads.
  /// @see https://drafts.csswg.org/css-fonts-4/#font-display-desc
  enum class FontDisplay : uint8
  {
    Auto,
    Block,
    Swap,
    Fallback,
    Optional,
  };

  consteval auto EnumKeywords(FontDisplay) noexcept
  {
    return KeywordTable<FontDisplay>({
      {FontDisplay::Auto, KeywordId::Auto},
      {FontDisplay::Block, KeywordId::Block},
      {FontDisplay::Swap, KeywordId::Swap},
      {FontDisplay::Fallback, KeywordId::Fallback},
      {FontDisplay::Optional, KeywordId::Optional},
    });
  }
}
