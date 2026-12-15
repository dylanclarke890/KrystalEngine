#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::used
{
  /// @brief The used position of `align-content` or `justify-content`, with `normal` resolved for the box,
  /// and `left`, `right` and `flow-*` resolved to start or end.
  enum class ContentPosition : uint8
  {
    Normal,
    Baseline,
    LastBaseline,
    Center,
    Start,
    End,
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
    });
  }
}
