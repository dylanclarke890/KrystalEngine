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
  enum class SelfPosition : uint8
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

  consteval auto EnumKeywords(SelfPosition) noexcept
  {
    return KeywordTable<SelfPosition>({
      {SelfPosition::Normal, KeywordId::Normal},
      {SelfPosition::Stretch, KeywordId::Stretch},
      {SelfPosition::Baseline, KeywordId::Baseline},
      {SelfPosition::LastBaseline, KeywordId::LastBaseline},
      {SelfPosition::Center, KeywordId::Center},
      {SelfPosition::Start, KeywordId::Start},
      {SelfPosition::End, KeywordId::End},
      {SelfPosition::AnchorCenter, KeywordId::AnchorCenter},
    });
  }
}
