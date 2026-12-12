#include "Krystal.Web/Css/SVG/Used/PointerEvents.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  computed::PointerEvents PointerEvents(const ComputedStyle &style) noexcept
  {
    return style.EffectiveInert() ? computed::PointerEvents::None : style.PointerEvents();
  }
}
