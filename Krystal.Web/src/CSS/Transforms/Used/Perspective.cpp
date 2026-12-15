#include "Krystal.Web/CSS/Transforms/Used/Perspective.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  float Perspective(const ComputedStyle &style) noexcept
  {
    return style.Perspective().UsedPerspective(style.UsedZoomForLength());
  }
}
