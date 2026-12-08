#include "Krystal.Web/Css/Compositing/Specified/BackgroundBlendMode.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::BackgroundBlendMode>>;
}
