#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::TransformFunction>;
  template class TypedValue<specified::TransformList>;
  template class TypedValue<specified::Transform>;
}
