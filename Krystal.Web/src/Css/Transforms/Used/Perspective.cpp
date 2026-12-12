#include "Krystal.Web/Css/Transforms/Used/Perspective.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::used
{
  float Perspective(const RenderStyle &style) noexcept
  {
    return style.Perspective().UsedPerspective(style.UsedZoomForLength());
  }
}
