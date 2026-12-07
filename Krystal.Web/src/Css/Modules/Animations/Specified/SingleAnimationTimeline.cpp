#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::SingleAnimationTimeline>;
  template class TypedValue<CommaSeparatedList<specified::SingleAnimationTimeline>>;
}
