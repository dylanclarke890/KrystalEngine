#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::PrimitiveLength<All>>;
  template struct SpecifiedType<specified::PrimitiveLength<NonNegative>>;
  template struct SpecifiedType<specified::PrimitiveLengthOrKeyword<NonNegative, keywords::Auto>>;
  template struct SpecifiedType<specified::PrimitiveLengthOrKeyword<NonNegative, keywords::None>>;
}
