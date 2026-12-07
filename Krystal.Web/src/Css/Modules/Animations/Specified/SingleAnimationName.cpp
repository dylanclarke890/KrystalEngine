#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationName.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::SingleAnimationName>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationName>>;
}
