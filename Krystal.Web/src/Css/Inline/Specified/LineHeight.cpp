#include "Krystal.Web/Css/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::LineHeight>;
  static_assert(SpecifiedStorage::IsInline<specified::LineHeight>);
}
