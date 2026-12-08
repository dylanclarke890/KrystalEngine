#include "Krystal.Web/Css/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::HyphenateLimitChars>;
  template struct SpecifiedType<specified::HyphenateLimitLines>;
}
