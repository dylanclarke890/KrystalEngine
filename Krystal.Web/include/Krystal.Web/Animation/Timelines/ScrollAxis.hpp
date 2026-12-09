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
      {ScrollAxis::Block, css::ValueId::Block},
      {ScrollAxis::Inline, css::ValueId::Inline},
      {ScrollAxis::X, css::ValueId::X},
      {ScrollAxis::Y, css::ValueId::Y},
    });
  }
}
