#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <single-animation-iteration-count> = infinite | <number [0,∞]>
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-iteration-count
  struct SingleAnimationIterationCount : NumericVariant<Number<NonNegative>, keywords::Infinite>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const SingleAnimationIterationCount &) const noexcept = default;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationIterationCount> = true;
}
