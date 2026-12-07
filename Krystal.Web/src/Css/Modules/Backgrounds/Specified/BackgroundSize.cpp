#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::BackgroundSize>;
  template class TypedValue<CommaSeparatedList<specified::BackgroundSize>>;
}
