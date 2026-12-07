#include "Krystal.Web/Css/Modules/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::SingleTransitionProperty>;
  template class TypedValue<CommaSeparatedList<specified::SingleTransitionProperty>>;
}
