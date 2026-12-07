#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::SingleAnimationTimeline>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationTimeline>>;
}
