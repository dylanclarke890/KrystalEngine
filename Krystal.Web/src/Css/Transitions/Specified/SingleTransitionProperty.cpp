#include "Krystal.Web/Css/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::SingleTransitionProperty>>;
}
