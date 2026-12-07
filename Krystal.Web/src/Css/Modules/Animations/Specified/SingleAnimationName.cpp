#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationName.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::SingleAnimationName>;
  template class TypedValue<CommaSeparatedList<specified::SingleAnimationName>>;
}
