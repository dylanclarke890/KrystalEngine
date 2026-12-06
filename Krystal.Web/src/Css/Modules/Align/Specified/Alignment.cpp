#include "Krystal.Web/Css/Modules/Align/Specified/Alignment.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::AlignContent>;
  template class TypedValue<specified::JustifyContent>;
  template class TypedValue<specified::AlignSelf>;
  template class TypedValue<specified::JustifySelf>;
  template class TypedValue<specified::AlignItems>;
  template class TypedValue<specified::JustifyItems>;
}
