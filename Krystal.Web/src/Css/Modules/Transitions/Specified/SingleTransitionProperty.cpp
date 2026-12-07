#include "Krystal.Web/Css/Modules/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::SingleTransitionProperty>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleTransitionProperty>>;
}
