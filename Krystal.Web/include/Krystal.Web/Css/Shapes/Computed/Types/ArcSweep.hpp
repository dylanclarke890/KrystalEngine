#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  // <arc-sweep> = cw | ccw
  // https://drafts.csswg.org/css-shapes-1/#typedef-shape-arc-sweep
  enum class ArcSweep : bool
  {
    Cw,
    Ccw,
  };

  consteval ArcSweep MaxEnumValue(ArcSweep) noexcept
  {
    return ArcSweep::Ccw;
  }

  consteval auto EnumKeywords(ArcSweep) noexcept
  {
    return KeywordTable<ArcSweep>({
      {ArcSweep::Cw, KeywordId::Cw},
      {ArcSweep::Ccw, KeywordId::Ccw},
    });
  }
}
