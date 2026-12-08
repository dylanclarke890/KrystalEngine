#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ImageOrNone>;
  template struct SpecifiedType<CommaSeparatedList<specified::ImageOrNone>>;
}
