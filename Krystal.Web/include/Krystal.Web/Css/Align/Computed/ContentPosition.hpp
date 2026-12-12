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
      {ContentPosition::Normal, KeywordId::Normal},
      {ContentPosition::Baseline, KeywordId::Baseline},
      {ContentPosition::LastBaseline, KeywordId::LastBaseline},
      {ContentPosition::Center, KeywordId::Center},
      {ContentPosition::Start, KeywordId::Start},
      {ContentPosition::End, KeywordId::End},
      {ContentPosition::FlexStart, KeywordId::FlexStart},
      {ContentPosition::FlexEnd, KeywordId::FlexEnd},
      {ContentPosition::Left, KeywordId::Left},
      {ContentPosition::Right, KeywordId::Right},
    });
  }
}
