#include "Krystal.Web/Css/UI/Used/Outline.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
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
