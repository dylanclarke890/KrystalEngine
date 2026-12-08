#include "Krystal.Web/Css/Inline/Specified/TextEdge.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TextBoxEdge>;
  template struct SpecifiedType<specified::LineFitEdge>;
}
