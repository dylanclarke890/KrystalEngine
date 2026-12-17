#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-small-caps
  enum class FontSynthesisSmallCaps : bool
  {
    Auto,
    None,
  };

  consteval FontSynthesisSmallCaps MaxEnumValue(FontSynthesisSmallCaps) noexcept
  {
    return FontSynthesisSmallCaps::None;
  }

  consteval auto EnumKeywords(FontSynthesisSmallCaps) noexcept
  {
    return KeywordTable<FontSynthesisSmallCaps>({
      {FontSynthesisSmallCaps::Auto, KeywordId::Auto},
      {FontSynthesisSmallCaps::None, KeywordId::None},
    });
  }

  KRYS_NODISCARD constexpr FontSynthesisSmallCaps InitialFontSynthesisSmallCaps() noexcept
  {
    return FontSynthesisSmallCaps::Auto;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FontSynthesisSmallCaps>
  {
    KRYS_NODISCARD constexpr web::FontSynthesisLonghandValue
      operator()(computed::FontSynthesisSmallCaps value) const noexcept
    {
      switch (value)
      {
        case computed::FontSynthesisSmallCaps::Auto: return web::FontSynthesisLonghandValue::Auto;
        case computed::FontSynthesisSmallCaps::None: return web::FontSynthesisLonghandValue::None;
      }
      krys_unreachable();
    }
  };
}
