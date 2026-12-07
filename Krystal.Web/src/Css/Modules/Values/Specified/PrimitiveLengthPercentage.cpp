#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLengthPercentage.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::PrimitiveLengthPercentage<All>>;
  template class TypedValue<specified::PrimitiveLengthPercentage<NonNegative>>;
  template class TypedValue<specified::PrimitiveLengthPercentage<NonNegativeUnzoomed>>;
  template class TypedValue<specified::PrimitiveLengthPercentageOrAuto<AllUnzoomed>>;
  template class TypedValue<specified::PrimitiveLengthPercentageOrAuto<NonNegative>>;
}
