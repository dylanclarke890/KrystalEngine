#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The position keyword of a computed `align-self`, `justify-self`, `align-items` or
  /// `justify-items`.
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
      {ItemPosition::Legacy, ValueId::Legacy},
      {ItemPosition::Auto, ValueId::Auto},
      {ItemPosition::Normal, ValueId::Normal},
      {ItemPosition::Stretch, ValueId::Stretch},
      {ItemPosition::Baseline, ValueId::Baseline},
      {ItemPosition::LastBaseline, ValueId::LastBaseline},
      {ItemPosition::Center, ValueId::Center},
      {ItemPosition::Start, ValueId::Start},
      {ItemPosition::End, ValueId::End},
      {ItemPosition::SelfStart, ValueId::SelfStart},
      {ItemPosition::SelfEnd, ValueId::SelfEnd},
      {ItemPosition::FlexStart, ValueId::FlexStart},
      {ItemPosition::FlexEnd, ValueId::FlexEnd},
      {ItemPosition::Left, ValueId::Left},
      {ItemPosition::Right, ValueId::Right},
      {ItemPosition::AnchorCenter, ValueId::AnchorCenter},
    });
  }

  /// @brief Whether `justify-items` was given `legacy`, which descendants inherit.
  enum class ItemPositionType : bool
  {
    NonLegacy,
    Legacy,
  };
}
