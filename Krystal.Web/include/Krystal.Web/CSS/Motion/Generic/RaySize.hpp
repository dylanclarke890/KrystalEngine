#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css
{
  /// @grammar <ray-size> = closest-side | closest-corner | farthest-side | farthest-corner | sides
  /// @see https://drafts.csswg.org/motion-1/#typedef-ray-size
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
      {RaySize::ClosestCorner, KeywordId::ClosestCorner},
      {RaySize::ClosestSide, KeywordId::ClosestSide},
      {RaySize::FarthestCorner, KeywordId::FarthestCorner},
      {RaySize::FarthestSide, KeywordId::FarthestSide},
      {RaySize::Sides, KeywordId::Sides},
    });
  }
}
