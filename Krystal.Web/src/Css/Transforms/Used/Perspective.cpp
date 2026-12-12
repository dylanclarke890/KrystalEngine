#include "Krystal.Web/Css/Transforms/Used/Perspective.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  float Perspective(const ComputedStyle &style) noexcept
  {
    return style.Perspective().UsedPerspective(style.UsedZoomForLength());
  }
}
