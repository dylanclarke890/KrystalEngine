#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-kerning
  enum class FontKerning : uint8
  {
    Auto,
    Normal,
    None,
  };

  consteval FontKerning MaxEnumValue(FontKerning) noexcept
  {
    return FontKerning::None;
  }

  consteval auto EnumKeywords(FontKerning) noexcept
  {
    return KeywordTable<FontKerning>({
      {FontKerning::Auto, KeywordId::Auto},
      {FontKerning::Normal, KeywordId::Normal},
      {FontKerning::None, KeywordId::None},
    });
  }

  KRYS_NODISCARD constexpr FontKerning InitialFontKerning() noexcept
  {
    return FontKerning::Auto;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FontKerning>
  {
    KRYS_NODISCARD constexpr web::Kerning operator()(computed::FontKerning value) const noexcept
    {
      switch (value)
      {
        case computed::FontKerning::Auto:   return web::Kerning::Auto;
        case computed::FontKerning::Normal: return web::Kerning::Normal;
        case computed::FontKerning::None:   return web::Kerning::NoShift;
      }
      krys_unreachable();
    }
  };
}
