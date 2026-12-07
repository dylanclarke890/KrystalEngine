#include "Krystal.Web/Css/Modules/Color/Specified/OpacityValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::OpacityValue>;
  static_assert(SpecifiedStorage::IsInline<specified::OpacityValue>);
}
