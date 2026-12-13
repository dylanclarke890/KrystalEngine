#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::used
{
  /// @brief The used position of `align-self`, `justify-self`, `align-items` or `justify-items`: the
  /// computed value with `auto` and `legacy` resolved for the box. `normal` is what the formatting context
  /// says it behaves as, which can be `normal` itself where the layout code resolves it.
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
    SelfStart,
    SelfEnd,
    FlowStart,
    FlowEnd,
    Left,
    Right,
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
      {ItemPosition::SelfStart, KeywordId::SelfStart},
      {ItemPosition::SelfEnd, KeywordId::SelfEnd},
      {ItemPosition::FlowStart, KeywordId::FlowStart},
      {ItemPosition::FlowEnd, KeywordId::FlowEnd},
      {ItemPosition::Left, KeywordId::Left},
      {ItemPosition::Right, KeywordId::Right},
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
