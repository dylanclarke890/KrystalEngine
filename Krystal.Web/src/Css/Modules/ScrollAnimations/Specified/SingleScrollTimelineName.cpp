#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/SingleScrollTimelineName.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::SingleScrollTimelineName>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleScrollTimelineName>>;
}
