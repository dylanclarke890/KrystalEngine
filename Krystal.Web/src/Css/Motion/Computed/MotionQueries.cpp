#include "Krystal.Web/Css/Motion/Computed/MotionQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasOffsetPath(const RenderStyle &style) noexcept
  {
    return !krys::HoldsAlternative<keywords::None>(style.OffsetPath());
  }
}
