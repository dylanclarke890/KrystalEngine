#include "Krystal.Web/CSS/UI/Used/Outline.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include <algorithm>

namespace krys::web::css::used
{
  float OutlineSize(const ComputedStyle &style) noexcept
  {
    auto zoom = style.UsedZoomForLength();
    return std::max(0.0f, css::ToUsed<float>(style.OutlineWidth(), zoom)
                            + css::ToUsed<float>(style.OutlineOffset(), zoom));
  }

  bool HasOutlineInVisualOverflow(const ComputedStyle &style) noexcept
  {
    return computed::HasOutline(style) && OutlineSize(style) > 0;
  }
}
