#include "Krystal.Web/Css/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool ShouldPlaceVerticalScrollbarOnLeft(const ComputedStyle &style) noexcept
  {
    return !style.GetWritingMode().IsAnyLeftToRight();
  }
}
