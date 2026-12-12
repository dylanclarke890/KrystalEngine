#include "Krystal.Web/Css/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasOutline(const ComputedStyle &style) noexcept
  {
    return style.OutlineStyle() != OutlineStyle::None && style.OutlineWidth().IsPositive();
  }
}
