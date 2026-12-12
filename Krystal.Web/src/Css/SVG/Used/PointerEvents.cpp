#include "Krystal.Web/Css/SVG/Used/PointerEvents.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::used
{
  computed::PointerEvents PointerEvents(const RenderStyle &style) noexcept
  {
    return style.EffectiveInert() ? computed::PointerEvents::None : style.PointerEvents();
  }
}
