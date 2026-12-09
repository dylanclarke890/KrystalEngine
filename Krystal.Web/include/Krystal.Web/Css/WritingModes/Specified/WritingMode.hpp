#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'writing-mode'> = horizontal-tb | vertical-lr | vertical-rl | sideways-lr | sideways-rl | lr-tb | rl-tb
  // | tb-rl | lr | rl | tb | horizontal-bt
  // https://drafts.csswg.org/css-writing-modes-3/#propdef-writing-mode
  using WritingMode =
    Variant<keywords::HorizontalTb, keywords::VerticalLr, keywords::VerticalRl, keywords::SidewaysLr,
            keywords::SidewaysRl, keywords::LrTb, keywords::RlTb, keywords::TbRl, keywords::Lr, keywords::Rl,
            keywords::Tb, keywords::HorizontalBt>;
}
