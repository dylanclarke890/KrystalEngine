#include "Krystal.Web/Css/Motion/Computed/MotionQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasOffsetPath(const ComputedStyle &style) noexcept
  {
    return !krys::HoldsAlternative<keywords::None>(style.OffsetPath());
  }
}
