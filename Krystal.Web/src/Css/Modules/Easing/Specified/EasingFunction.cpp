#include "Krystal.Web/Css/Modules/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::EasingFunction>;
  template class TypedValue<CommaSeparatedList<specified::EasingFunction>>;
}
