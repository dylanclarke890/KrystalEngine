#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool ShouldPlaceVerticalScrollbarOnLeft(const ComputedStyle &style) noexcept
  {
    return !style.GetWritingMode().IsAnyLeftToRight();
  }
}
