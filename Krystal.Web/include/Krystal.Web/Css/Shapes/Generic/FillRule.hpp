#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css
{
  // <'fill-rule'> = nonzero | evenodd
  // https://svgwg.org/svg2-draft/painting.html#FillRuleProperty
  enum class FillRule : bool
  {
    Nonzero,
    Evenodd,
  };

  consteval FillRule MaxEnumValue(FillRule) noexcept
  {
    return FillRule::Evenodd;
  }

  consteval auto EnumKeywords(FillRule) noexcept
  {
    return KeywordTable<FillRule>({
      {FillRule::Nonzero, KeywordId::Nonzero},
      {FillRule::Evenodd, KeywordId::Evenodd},
    });
  }
}
