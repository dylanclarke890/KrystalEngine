#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::PrimitiveLength<All>>;
  template class TypedValue<specified::PrimitiveLength<NonNegative>>;
  template class TypedValue<specified::PrimitiveLengthOrKeyword<NonNegative, keywords::Auto>>;
  template class TypedValue<specified::PrimitiveLengthOrKeyword<NonNegative, keywords::None>>;
}
