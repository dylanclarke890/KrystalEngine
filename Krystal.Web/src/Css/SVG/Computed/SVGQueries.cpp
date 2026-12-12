#include "Krystal.Web/Css/SVG/Computed/SVGQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasMarkers(const RenderStyle &style) noexcept
  {
    return !style.MarkerStart().IsNone() || !style.MarkerMid().IsNone() || !style.MarkerEnd().IsNone();
  }
}
