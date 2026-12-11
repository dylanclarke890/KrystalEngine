#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css
{
  // <ray-size> = closest-side | closest-corner | farthest-side | farthest-corner | sides
  // https://drafts.csswg.org/motion-1/#typedef-ray-size
  enum class RaySize : uint8
  {
    ClosestCorner,
    ClosestSide,
    FarthestCorner,
    FarthestSide,
    Sides,
  };

  consteval RaySize MaxEnumValue(RaySize) noexcept
  {
    return RaySize::Sides;
  }

  consteval auto EnumKeywords(RaySize) noexcept
  {
    return KeywordTable<RaySize>({
      {RaySize::ClosestCorner, ValueId::ClosestCorner},
      {RaySize::ClosestSide, ValueId::ClosestSide},
      {RaySize::FarthestCorner, ValueId::FarthestCorner},
      {RaySize::FarthestSide, ValueId::FarthestSide},
      {RaySize::Sides, ValueId::Sides},
    });
  }
}
