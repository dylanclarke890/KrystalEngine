#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionTryFallback.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::PositionTryFallback>;
  template class TypedValue<CommaSeparatedList<specified::PositionTryFallback>>;
}
