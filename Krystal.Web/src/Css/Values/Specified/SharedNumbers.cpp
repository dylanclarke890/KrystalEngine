#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::Number<>>;
  template struct SpecifiedType<specified::Number<NonNegative>>;
  template struct SpecifiedType<specified::Integer<>>;
  template struct SpecifiedType<specified::CountOrAuto>;
  template struct SpecifiedType<specified::Length<>>;
  template struct SpecifiedType<specified::Length<NonNegative>>;
  template struct SpecifiedType<specified::LengthOrAuto>;
  template struct SpecifiedType<specified::LengthOrNone>;
  template struct SpecifiedType<specified::LengthPercentage<>>;
  template struct SpecifiedType<specified::LengthPercentage<NonNegative>>;
  template struct SpecifiedType<specified::LengthPercentage<NonNegativeUnzoomed>>;
  template struct SpecifiedType<specified::LengthPercentageOrAuto<AllUnzoomed>>;
  template struct SpecifiedType<specified::LengthPercentageOrAuto<NonNegative>>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::Time<>, 0>>>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::Time<NonNegative>, 0>>>;
}
