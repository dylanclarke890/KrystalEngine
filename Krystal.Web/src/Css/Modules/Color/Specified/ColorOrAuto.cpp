#include "Krystal.Web/Css/Modules/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ColorOrAuto>;

  static_assert(SpecifiedStorage::IsInline<specified::Color>);
}
