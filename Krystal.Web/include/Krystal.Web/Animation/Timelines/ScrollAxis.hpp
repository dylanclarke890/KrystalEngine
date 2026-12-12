#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web
{
  enum class ScrollAxis : uint8
  {
    Block,
    Inline,
    X,
    Y,
  };

  consteval auto EnumKeywords(ScrollAxis) noexcept
  {
    return css::KeywordTable<ScrollAxis>({
      {ScrollAxis::Block, css::KeywordId::Block},
      {ScrollAxis::Inline, css::KeywordId::Inline},
      {ScrollAxis::X, css::KeywordId::X},
      {ScrollAxis::Y, css::KeywordId::Y},
    });
  }
}
