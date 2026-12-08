#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTiming.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationDuration, 0>>>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationIterationCount, 0>>>;
}
