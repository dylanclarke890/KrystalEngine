#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-optical-sizing
  enum class FontOpticalSizing : bool
  {
    Auto,
    None,
  };

  consteval FontOpticalSizing MaxEnumValue(FontOpticalSizing) noexcept
  {
    return FontOpticalSizing::None;
  }

  consteval auto EnumKeywords(FontOpticalSizing) noexcept
  {
    return KeywordTable<FontOpticalSizing>({
      {FontOpticalSizing::Auto, KeywordId::Auto},
      {FontOpticalSizing::None, KeywordId::None},
    });
  }

  KRYS_NODISCARD constexpr FontOpticalSizing InitialFontOpticalSizing() noexcept
  {
    return FontOpticalSizing::Auto;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FontOpticalSizing>
  {
    KRYS_NODISCARD constexpr web::FontOpticalSizing
      operator()(computed::FontOpticalSizing value) const noexcept
    {
      switch (value)
      {
        case computed::FontOpticalSizing::Auto: return web::FontOpticalSizing::Auto;
        case computed::FontOpticalSizing::None: return web::FontOpticalSizing::None;
      }
      krys_unreachable();
    }
  };
}
