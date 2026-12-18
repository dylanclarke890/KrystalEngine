#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-position
  enum class FontVariantPosition : uint8
  {
    Normal,
    Sub,
    Super,
  };

  consteval FontVariantPosition MaxEnumValue(FontVariantPosition) noexcept
  {
    return FontVariantPosition::Super;
  }

  consteval auto EnumKeywords(FontVariantPosition) noexcept
  {
    return KeywordTable<FontVariantPosition>({
      {FontVariantPosition::Normal, KeywordId::Normal},
      {FontVariantPosition::Sub, KeywordId::Sub},
      {FontVariantPosition::Super, KeywordId::Super},
    });
  }

  KRYS_NODISCARD constexpr FontVariantPosition InitialFontVariantPosition() noexcept
  {
    return FontVariantPosition::Normal;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FontVariantPosition>
  {
    KRYS_NODISCARD constexpr web::FontVariantPosition
      operator()(computed::FontVariantPosition value) const noexcept
    {
      switch (value)
      {
        case computed::FontVariantPosition::Normal: return web::FontVariantPosition::Normal;
        case computed::FontVariantPosition::Sub:    return web::FontVariantPosition::Subscript;
        case computed::FontVariantPosition::Super:  return web::FontVariantPosition::Superscript;
      }
      krys_unreachable();
    }
  };
}
