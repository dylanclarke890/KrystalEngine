#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTiming.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationDuration>>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationIterationCount>>;
}
