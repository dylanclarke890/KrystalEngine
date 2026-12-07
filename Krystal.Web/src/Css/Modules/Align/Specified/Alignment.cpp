#include "Krystal.Web/Css/Modules/Align/Specified/Alignment.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::AlignContent>;
  template struct SpecifiedType<specified::JustifyContent>;
  template struct SpecifiedType<specified::AlignSelf>;
  template struct SpecifiedType<specified::JustifySelf>;
  template struct SpecifiedType<specified::AlignItems>;
  template struct SpecifiedType<specified::JustifyItems>;
}
