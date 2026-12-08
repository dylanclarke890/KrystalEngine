#include "Krystal.Web/Css/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::FontWeight>;
  static_assert(SpecifiedStorage::IsInline<specified::FontWeight>);
}
