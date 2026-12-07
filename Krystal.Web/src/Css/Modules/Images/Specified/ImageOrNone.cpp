#include "Krystal.Web/Css/Modules/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::ImageOrNone>;
  template class TypedValue<CommaSeparatedList<specified::ImageOrNone>>;
}
