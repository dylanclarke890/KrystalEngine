#include "Krystal.Web/Css/UI/Used/Outline.hpp"
#include "Krystal.Web/Css/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"
#include <algorithm>

namespace krys::web::css::used
{
  float OutlineSize(const RenderStyle &style) noexcept
  {
    auto zoom = style.UsedZoomForLength();
    return std::max(0.0f, Evaluate<float>(style.OutlineWidth(), zoom)
                            + Evaluate<float>(style.OutlineOffset(), zoom));
  }

  bool HasOutlineInVisualOverflow(const RenderStyle &style) noexcept
  {
    return computed::HasOutline(style) && OutlineSize(style) > 0;
  }
}
