#include "Krystal.Web/Css/Values/Specified/PrimitiveLengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::PrimitiveLengthPercentage<All>>;
  template struct SpecifiedType<specified::PrimitiveLengthPercentage<NonNegative>>;
  template struct SpecifiedType<specified::PrimitiveLengthPercentage<NonNegativeUnzoomed>>;
  template struct SpecifiedType<specified::PrimitiveLengthPercentageOrAuto<AllUnzoomed>>;
  template struct SpecifiedType<specified::PrimitiveLengthPercentageOrAuto<NonNegative>>;
}
