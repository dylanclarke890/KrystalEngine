#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief The position keyword of a computed `align-content` or `justify-content`.
  // https://drafts.csswg.org/css-align-3/#typedef-content-position
  enum class ContentPosition : uint8
  {
    Normal,
    Baseline,
    LastBaseline,
    Center,
    Start,
    End,
    FlexStart,
    FlexEnd,
    Left,
    Right,
  };

  consteval auto EnumKeywords(ContentPosition) noexcept
  {
    return KeywordTable<ContentPosition>({
      {ContentPosition::Normal, ValueId::Normal},
      {ContentPosition::Baseline, ValueId::Baseline},
      {ContentPosition::LastBaseline, ValueId::LastBaseline},
      {ContentPosition::Center, ValueId::Center},
      {ContentPosition::Start, ValueId::Start},
      {ContentPosition::End, ValueId::End},
      {ContentPosition::FlexStart, ValueId::FlexStart},
      {ContentPosition::FlexEnd, ValueId::FlexEnd},
      {ContentPosition::Left, ValueId::Left},
      {ContentPosition::Right, ValueId::Right},
    });
  }
}
