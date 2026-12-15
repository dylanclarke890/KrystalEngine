#include "Krystal.Web/CSS/UI/Used/PointerEvents.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  computed::PointerEvents PointerEvents(const ComputedStyle &style) noexcept
  {
    return style.EffectiveInert() ? computed::PointerEvents::None : style.PointerEvents();
  }
}
