#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css
{
  // <radial-extent> = closest-corner | closest-side | farthest-corner | farthest-side
  // https://drafts.csswg.org/css-images-3/#typedef-radial-extent
  enum class RadialExtent : uint8
  {
    ClosestCorner,
    ClosestSide,
    FarthestCorner,
    FarthestSide,
  };

  consteval RadialExtent MaxEnumValue(RadialExtent) noexcept
  {
    return RadialExtent::FarthestSide;
  }

  consteval auto EnumKeywords(RadialExtent) noexcept
  {
    return KeywordTable<RadialExtent>({
      {RadialExtent::ClosestCorner, ValueId::ClosestCorner},
      {RadialExtent::ClosestSide, ValueId::ClosestSide},
      {RadialExtent::FarthestCorner, ValueId::FarthestCorner},
      {RadialExtent::FarthestSide, ValueId::FarthestSide},
    });
  }
}
