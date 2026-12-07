#include "Krystal.Web/Css/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ColorOrAuto>;

  static_assert(SpecifiedStorage::IsInline<specified::Color>);
}
