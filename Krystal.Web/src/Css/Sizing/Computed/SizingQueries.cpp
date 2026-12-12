#include "Krystal.Web/Css/Sizing/Computed/SizingQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasAutoLengthContainIntrinsicSize(const ComputedStyle &style) noexcept
  {
    return style.ContainIntrinsicWidth().HasAuto() || style.ContainIntrinsicHeight().HasAuto();
  }
}
