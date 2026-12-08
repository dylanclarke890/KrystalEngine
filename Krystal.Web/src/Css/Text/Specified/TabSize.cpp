#include "Krystal.Web/Css/Text/Specified/TabSize.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TabSize>;
  static_assert(SpecifiedStorage::IsInline<specified::TabSize>);
}
