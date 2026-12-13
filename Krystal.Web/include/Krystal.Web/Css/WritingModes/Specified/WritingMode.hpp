#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'writing-mode'> = horizontal-tb | vertical-lr | vertical-rl | sideways-lr | sideways-rl | lr-tb | rl-tb
  // | tb-rl | lr | rl | tb
  // https://drafts.csswg.org/css-writing-modes-3/#propdef-writing-mode
  struct WritingMode : OneOf<keywords::HorizontalTb, keywords::VerticalLr, keywords::VerticalRl,
                             keywords::SidewaysLr, keywords::SidewaysRl, keywords::LrTb, keywords::RlTb,
                             keywords::TbRl, keywords::Lr, keywords::Rl, keywords::Tb>
  {
    using OneOf::OneOf;
  };
}
