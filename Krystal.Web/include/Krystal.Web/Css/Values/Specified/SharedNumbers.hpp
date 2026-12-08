#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

// The numbers that are the whole value of several properties.
namespace krys::web::css::specified
{
  using CountOrAuto = NumericVariant<Integer<Positive>, keywords::Auto>;
  using LengthOrAuto = NumericVariant<Length<NonNegative>, keywords::Auto>;
  using LengthOrNone = NumericVariant<Length<NonNegative>, keywords::None>;

  template <Range R>
  using LengthPercentageOrAuto = NumericVariant<LengthPercentage<R>, keywords::Auto>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::Time<>> = true;

  template <>
  constexpr inline bool IsListItem<specified::Time<NonNegative>> = true;

  // Instantiated in SharedNumbers.cpp.
  extern template struct SpecifiedType<specified::Number<>>;
  extern template struct SpecifiedType<specified::Number<NonNegative>>;
  extern template struct SpecifiedType<specified::Integer<>>;
  extern template struct SpecifiedType<specified::CountOrAuto>;
  extern template struct SpecifiedType<specified::Length<>>;
  extern template struct SpecifiedType<specified::Length<NonNegative>>;
  extern template struct SpecifiedType<specified::LengthOrAuto>;
  extern template struct SpecifiedType<specified::LengthOrNone>;
  extern template struct SpecifiedType<specified::LengthPercentage<>>;
  extern template struct SpecifiedType<specified::LengthPercentage<NonNegative>>;
  extern template struct SpecifiedType<specified::LengthPercentage<NonNegativeUnzoomed>>;
  extern template struct SpecifiedType<specified::LengthPercentageOrAuto<AllUnzoomed>>;
  extern template struct SpecifiedType<specified::LengthPercentageOrAuto<NonNegative>>;
  extern template struct SpecifiedType<CommaSeparated<SmallList<specified::Time<>, 0>>>;
  extern template struct SpecifiedType<CommaSeparated<SmallList<specified::Time<NonNegative>, 0>>>;
}
