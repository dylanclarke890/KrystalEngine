#include "Krystal.Web/Css/Color/Specified/OpacityValue.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::OpacityValue>;
  static_assert(SpecifiedStorage::IsInline<specified::OpacityValue>);
}
