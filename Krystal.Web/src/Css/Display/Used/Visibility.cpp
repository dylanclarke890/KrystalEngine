#include "Krystal.Web/Css/Display/Used/Visibility.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::used
{
  computed::Visibility Visibility(const RenderStyle &style) noexcept
  {
    if (style.IsForceHidden()) KRYS_UNLIKELY
    {
      return computed::Visibility::Hidden;
    }
    return style.Visibility();
  }
}
