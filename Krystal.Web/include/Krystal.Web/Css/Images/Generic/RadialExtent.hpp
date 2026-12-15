#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css
{
  /// @grammar <radial-extent> = closest-corner | closest-side | farthest-corner | farthest-side
  /// @see https://drafts.csswg.org/css-images-3/#typedef-radial-extent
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
      {RadialExtent::ClosestCorner, KeywordId::ClosestCorner},
      {RadialExtent::ClosestSide, KeywordId::ClosestSide},
      {RadialExtent::FarthestCorner, KeywordId::FarthestCorner},
      {RadialExtent::FarthestSide, KeywordId::FarthestSide},
    });
  }
}
