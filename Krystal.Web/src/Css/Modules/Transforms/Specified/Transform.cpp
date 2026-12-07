#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TransformFunction>;
  template struct SpecifiedType<specified::TransformList>;
  template struct SpecifiedType<specified::Transform>;
}
