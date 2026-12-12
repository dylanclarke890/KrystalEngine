#include "Krystal.Web/Css/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasOutline(const RenderStyle &style) noexcept
  {
    return style.OutlineStyle() != OutlineStyle::None && style.OutlineWidth().IsPositive();
  }
}
