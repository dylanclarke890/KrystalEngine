#include "Krystal.Web/Css/Color/Specified/OpacityValue.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::OpacityValue>;
  static_assert(SpecifiedStorage::IsInline<specified::OpacityValue>);
}
