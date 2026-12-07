#include "Krystal.Web/Css/Modules/Backgrounds/Specified/FillBox.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::FillBox>;
  template struct SpecifiedType<CommaSeparatedList<specified::FillBox>>;
}
