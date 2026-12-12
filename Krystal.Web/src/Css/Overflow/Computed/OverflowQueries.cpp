#include "Krystal.Web/Css/Overflow/Computed/OverflowQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool IsOverflowVisible(const RenderStyle &style) noexcept
  {
    return style.OverflowX() == Overflow::Visible || style.OverflowY() == Overflow::Visible;
  }
}
