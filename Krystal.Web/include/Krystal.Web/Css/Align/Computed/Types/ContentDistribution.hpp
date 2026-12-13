#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::computed
{
  /// @brief How the extra space is shared between the alignment subjects.
  // <content-distribution> = space-between | space-around | space-evenly | stretch
  // https://drafts.csswg.org/css-align/#typedef-content-distribution
  enum class ContentDistribution : uint8
  {
    SpaceBetween,
    SpaceAround,
    SpaceEvenly,
    Stretch,
  };

  consteval ContentDistribution MaxEnumValue(ContentDistribution) noexcept
  {
    return ContentDistribution::Stretch;
  }

  consteval auto EnumKeywords(ContentDistribution) noexcept
  {
    return KeywordTable<ContentDistribution>({
      {ContentDistribution::SpaceBetween, KeywordId::SpaceBetween},
      {ContentDistribution::SpaceAround, KeywordId::SpaceAround},
      {ContentDistribution::SpaceEvenly, KeywordId::SpaceEvenly},
      {ContentDistribution::Stretch, KeywordId::Stretch},
    });
  }
}
