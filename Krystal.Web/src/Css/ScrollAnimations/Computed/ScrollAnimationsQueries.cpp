#include "Krystal.Web/Css/ScrollAnimations/Computed/ScrollAnimationsQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasScrollTimelines(const RenderStyle &style) noexcept
  {
    return !style.GetScrollTimelines().empty() || !style.ScrollTimelineNames().IsNone();
  }

  bool HasViewTimelines(const RenderStyle &style) noexcept
  {
    return !style.GetViewTimelines().empty() || !style.ViewTimelineNames().IsNone();
  }
}
