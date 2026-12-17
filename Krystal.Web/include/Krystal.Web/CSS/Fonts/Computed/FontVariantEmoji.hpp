#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-emoji
  enum class FontVariantEmoji : uint8
  {
    Normal,
    Text,
    Emoji,
    Unicode,
  };

  consteval FontVariantEmoji MaxEnumValue(FontVariantEmoji) noexcept
  {
    return FontVariantEmoji::Unicode;
  }

  consteval auto EnumKeywords(FontVariantEmoji) noexcept
  {
    return KeywordTable<FontVariantEmoji>({
      {FontVariantEmoji::Normal, KeywordId::Normal},
      {FontVariantEmoji::Text, KeywordId::Text},
      {FontVariantEmoji::Emoji, KeywordId::Emoji},
      {FontVariantEmoji::Unicode, KeywordId::Unicode},
    });
  }

  KRYS_NODISCARD constexpr FontVariantEmoji InitialFontVariantEmoji() noexcept
  {
    return FontVariantEmoji::Normal;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FontVariantEmoji>
  {
    KRYS_NODISCARD constexpr web::FontVariantEmoji operator()(computed::FontVariantEmoji value) const noexcept
    {
      switch (value)
      {
        case computed::FontVariantEmoji::Normal:  return web::FontVariantEmoji::Normal;
        case computed::FontVariantEmoji::Text:    return web::FontVariantEmoji::Text;
        case computed::FontVariantEmoji::Emoji:   return web::FontVariantEmoji::Emoji;
        case computed::FontVariantEmoji::Unicode: return web::FontVariantEmoji::Unicode;
      }
      krys_unreachable();
    }
  };
}
