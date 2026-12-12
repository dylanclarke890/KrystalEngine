#include "Krystal.Web/Css/Sizing/Computed/SizingQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasAutoLengthContainIntrinsicSize(const RenderStyle &style) noexcept
  {
    return style.ContainIntrinsicWidth().HasAuto() || style.ContainIntrinsicHeight().HasAuto();
  }
}
