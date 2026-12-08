#include "Krystal.Web/Css/Backgrounds/Specified/RepeatStyle.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparated<SmallList<specified::RepeatStyle, 0>>>;
}
