#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::used
{
  /// @brief The used position of `align-self`, `justify-self`, `align-items` or `justify-items`: the
  /// computed value with `auto` and `legacy` resolved for the box, and `self-*`, `left`, `right` and `flow-*`
  /// resolved to start or end. `normal` is what the formatting context says it behaves as, which can be
  /// `normal` itself where the layout code resolves it.
  // https://drafts.csswg.org/css-align-3/#typedef-self-position
  enum class ItemPosition : uint8
  {
    Normal,
    Stretch,
    Baseline,
    LastBaseline,
    Center,
    Start,
    End,
    AnchorCenter,
  };

  consteval auto EnumKeywords(ItemPosition) noexcept
  {
    return KeywordTable<ItemPosition>({
      {ItemPosition::Normal, KeywordId::Normal},
      {ItemPosition::Stretch, KeywordId::Stretch},
      {ItemPosition::Baseline, KeywordId::Baseline},
      {ItemPosition::LastBaseline, KeywordId::LastBaseline},
      {ItemPosition::Center, KeywordId::Center},
      {ItemPosition::Start, KeywordId::Start},
      {ItemPosition::End, KeywordId::End},
      {ItemPosition::AnchorCenter, KeywordId::AnchorCenter},
    });
  }

  /// @brief Whether `justify-items` was given `legacy`, which descendants inherit.
  enum class ItemPositionType : bool
  {
    NonLegacy,
    Legacy,
  };
}
