#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-caps
  enum class FontVariantCaps : uint8
  {
    Normal,
    SmallCaps,
    AllSmallCaps,
    PetiteCaps,
    AllPetiteCaps,
    Unicase,
    TitlingCaps,
  };

  consteval FontVariantCaps MaxEnumValue(FontVariantCaps) noexcept
  {
    return FontVariantCaps::TitlingCaps;
  }

  consteval auto EnumKeywords(FontVariantCaps) noexcept
  {
    return KeywordTable<FontVariantCaps>({
      {FontVariantCaps::Normal, KeywordId::Normal},
      {FontVariantCaps::SmallCaps, KeywordId::SmallCaps},
      {FontVariantCaps::AllSmallCaps, KeywordId::AllSmallCaps},
      {FontVariantCaps::PetiteCaps, KeywordId::PetiteCaps},
      {FontVariantCaps::AllPetiteCaps, KeywordId::AllPetiteCaps},
      {FontVariantCaps::Unicase, KeywordId::Unicase},
      {FontVariantCaps::TitlingCaps, KeywordId::TitlingCaps},
    });
  }

  KRYS_NODISCARD constexpr FontVariantCaps InitialFontVariantCaps() noexcept
  {
    return FontVariantCaps::Normal;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::FontVariantCaps>
  {
    KRYS_NODISCARD constexpr web::FontVariantCaps operator()(computed::FontVariantCaps value) const noexcept
    {
      switch (value)
      {
        case computed::FontVariantCaps::Normal:        return web::FontVariantCaps::Normal;
        case computed::FontVariantCaps::SmallCaps:     return web::FontVariantCaps::Small;
        case computed::FontVariantCaps::AllSmallCaps:  return web::FontVariantCaps::AllSmall;
        case computed::FontVariantCaps::PetiteCaps:    return web::FontVariantCaps::Petite;
        case computed::FontVariantCaps::AllPetiteCaps: return web::FontVariantCaps::AllPetite;
        case computed::FontVariantCaps::Unicase:       return web::FontVariantCaps::Unicase;
        case computed::FontVariantCaps::TitlingCaps:   return web::FontVariantCaps::Titling;
      }
      krys_unreachable();
    }
  };
}
