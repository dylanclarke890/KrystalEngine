#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ImageOrNone>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::ImageOrNone, 0>>>;
}
