#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-weight
  enum class FontSynthesisWeight : bool
  {
    Auto,
    None,
  };

  consteval FontSynthesisWeight MaxEnumValue(FontSynthesisWeight) noexcept
  {
    return FontSynthesisWeight::None;
  }

  consteval auto EnumKeywords(FontSynthesisWeight) noexcept
  {
    return KeywordTable<FontSynthesisWeight>({
      {FontSynthesisWeight::Auto, KeywordId::Auto},
      {FontSynthesisWeight::None, KeywordId::None},
    });
  }

  KRYS_NODISCARD constexpr FontSynthesisWeight InitialFontSynthesisWeight() noexcept
  {
    return FontSynthesisWeight::Auto;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FontSynthesisWeight>
  {
    KRYS_NODISCARD constexpr web::FontSynthesisLonghandValue
      operator()(computed::FontSynthesisWeight value) const noexcept
    {
      switch (value)
      {
        case computed::FontSynthesisWeight::Auto: return web::FontSynthesisLonghandValue::Auto;
        case computed::FontSynthesisWeight::None: return web::FontSynthesisLonghandValue::None;
      }
      krys_unreachable();
    }
  };
}
