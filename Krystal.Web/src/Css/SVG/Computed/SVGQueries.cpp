#include "Krystal.Web/Css/SVG/Computed/SVGQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasMarkers(const ComputedStyle &style) noexcept
  {
    return !style.MarkerStart().IsNone() || !style.MarkerMid().IsNone() || !style.MarkerEnd().IsNone();
  }
}
