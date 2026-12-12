#include "Krystal.Web/Css/ScrollAnimations/Computed/ScrollAnimationsQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasScrollTimelines(const ComputedStyle &style) noexcept
  {
    return !style.GetScrollTimelines().empty() || !style.ScrollTimelineNames().IsNone();
  }

  bool HasViewTimelines(const ComputedStyle &style) noexcept
  {
    return !style.GetViewTimelines().empty() || !style.ViewTimelineNames().IsNone();
  }
}
