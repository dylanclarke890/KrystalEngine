#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-style
  enum class FontSynthesisStyle : bool
  {
    Auto,
    None,
  };

  consteval FontSynthesisStyle MaxEnumValue(FontSynthesisStyle) noexcept
  {
    return FontSynthesisStyle::None;
  }

  consteval auto EnumKeywords(FontSynthesisStyle) noexcept
  {
    return KeywordTable<FontSynthesisStyle>({
      {FontSynthesisStyle::Auto, KeywordId::Auto},
      {FontSynthesisStyle::None, KeywordId::None},
    });
  }

  KRYS_NODISCARD constexpr FontSynthesisStyle InitialFontSynthesisStyle() noexcept
  {
    return FontSynthesisStyle::Auto;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FontSynthesisStyle>
  {
    KRYS_NODISCARD constexpr web::FontSynthesisLonghandValue
      operator()(computed::FontSynthesisStyle value) const noexcept
    {
      switch (value)
      {
        case computed::FontSynthesisStyle::Auto: return web::FontSynthesisLonghandValue::Auto;
        case computed::FontSynthesisStyle::None: return web::FontSynthesisLonghandValue::None;
      }
      krys_unreachable();
    }
  };
}
