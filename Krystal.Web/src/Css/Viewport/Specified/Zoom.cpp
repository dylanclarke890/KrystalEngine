#include "Krystal.Web/Css/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::Zoom>;
  static_assert(SpecifiedStorage::IsInline<specified::Zoom>);
}
