#include "Krystal.Web/Css/Animations/Specified/SingleAnimationName.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationName>>;
}
