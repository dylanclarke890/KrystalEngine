#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::StrokeWidth>;
  static_assert(SpecifiedStorage::IsInline<specified::StrokeWidth>);
  template struct SpecifiedType<specified::StrokeDashoffset>;
  static_assert(SpecifiedStorage::IsInline<specified::StrokeDashoffset>);
  template struct SpecifiedType<specified::StrokeDasharray>;
}
