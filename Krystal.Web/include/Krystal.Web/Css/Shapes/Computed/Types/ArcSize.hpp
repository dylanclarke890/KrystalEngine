#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  // <arc-size> = large | small
  // https://drafts.csswg.org/css-shapes-1/#typedef-shape-arc-size
  enum class ArcSize : bool
  {
    Large,
    Small,
  };

  consteval ArcSize MaxEnumValue(ArcSize) noexcept
  {
    return ArcSize::Small;
  }

  consteval auto EnumKeywords(ArcSize) noexcept
  {
    return KeywordTable<ArcSize>({
      {ArcSize::Large, KeywordId::Large},
      {ArcSize::Small, KeywordId::Small},
    });
  }
}
