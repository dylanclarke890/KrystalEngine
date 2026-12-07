#include "Krystal.Web/Css/Modules/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::EasingFunction>;
  template struct SpecifiedType<CommaSeparatedList<specified::EasingFunction>>;
}
