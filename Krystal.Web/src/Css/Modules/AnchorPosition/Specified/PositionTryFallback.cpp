#include "Krystal.Web/Css/Modules/AnchorPosition/Specified/PositionTryFallback.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::PositionTryFallback>;
  template struct SpecifiedType<CommaSeparatedList<specified::PositionTryFallback>>;
}
