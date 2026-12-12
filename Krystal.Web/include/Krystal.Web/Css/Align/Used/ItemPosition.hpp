#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::used
{
  /// @brief The used position of `align-self`, `justify-self`, `align-items` or `justify-items`: the
  /// computed value with `normal`, `auto` and `legacy` resolved for the box.
  // https://drafts.csswg.org/css-align-3/#typedef-self-position
  enum class ItemPosition : uint8
  {
    Legacy,
    Auto,
    Normal,
    Stretch,
    Baseline,
    LastBaseline,
    Center,
    Start,
    End,
    SelfStart,
    SelfEnd,
    FlexStart,
    FlexEnd,
    Left,
    Right,
    AnchorCenter,
  };

  consteval auto EnumKeywords(ItemPosition) noexcept
  {
    return KeywordTable<ItemPosition>({
      {ItemPosition::Legacy, KeywordId::Legacy},
      {ItemPosition::Auto, KeywordId::Auto},
      {ItemPosition::Normal, KeywordId::Normal},
      {ItemPosition::Stretch, KeywordId::Stretch},
      {ItemPosition::Baseline, KeywordId::Baseline},
      {ItemPosition::LastBaseline, KeywordId::LastBaseline},
      {ItemPosition::Center, KeywordId::Center},
      {ItemPosition::Start, KeywordId::Start},
      {ItemPosition::End, KeywordId::End},
      {ItemPosition::SelfStart, KeywordId::SelfStart},
      {ItemPosition::SelfEnd, KeywordId::SelfEnd},
      {ItemPosition::FlexStart, KeywordId::FlexStart},
      {ItemPosition::FlexEnd, KeywordId::FlexEnd},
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
