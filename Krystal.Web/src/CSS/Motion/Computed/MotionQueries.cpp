#include "Krystal.Web/CSS/Motion/Computed/MotionQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasOffsetPath(const ComputedStyle &style) noexcept
  {
    return !krys::HoldsAlternative<keywords::None>(style.OffsetPath());
  }
}
