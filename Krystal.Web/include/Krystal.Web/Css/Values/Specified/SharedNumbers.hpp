#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

// The numbers that are the whole value of several properties.
namespace krys::web::css::specified
{
  using CountOrAuto = NumericVariant<Integer<Positive>, keywords::Auto>;
  using LengthOrAuto = NumericVariant<Length<NonNegative>, keywords::Auto>;
  using LengthOrNone = NumericVariant<Length<NonNegative>, keywords::None>;

  template <NumericRange R>
  using LengthPercentageOrAuto = NumericVariant<LengthPercentage<R>, keywords::Auto>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::Time<>> = true;

  template <>
  constexpr inline bool IsListItem<specified::Time<NonNegative>> = true;
}
