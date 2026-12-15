#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  computed::Visibility Visibility(const ComputedStyle &style) noexcept
  {
    if (style.IsForceHidden()) KRYS_UNLIKELY
    {
      return computed::Visibility::Hidden;
    }
    return style.Visibility();
  }
}
