#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The `<content-distribution>` of a computed `align-content` or `justify-content`; `Default` when
  /// it has none.
  // https://drafts.csswg.org/css-align-3/#typedef-content-distribution
  enum class ContentDistribution : uint8
  {
    Default,
    SpaceBetween,
    SpaceAround,
    SpaceEvenly,
    Stretch,
  };

  consteval auto EnumKeywords(ContentDistribution) noexcept
  {
    return KeywordTable<ContentDistribution>({
      {ContentDistribution::Default, KeywordId::Default},
      {ContentDistribution::SpaceBetween, KeywordId::SpaceBetween},
      {ContentDistribution::SpaceAround, KeywordId::SpaceAround},
      {ContentDistribution::SpaceEvenly, KeywordId::SpaceEvenly},
      {ContentDistribution::Stretch, KeywordId::Stretch},
    });
  }
}
