#include "Krystal.Web/Css/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool ShouldPlaceVerticalScrollbarOnLeft(const RenderStyle &style) noexcept
  {
    return !style.GetWritingMode().IsAnyLeftToRight();
  }
}
