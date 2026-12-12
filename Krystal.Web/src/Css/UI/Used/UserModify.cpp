#include "Krystal.Web/Css/UI/Used/UserModify.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::used
{
  computed::UserModify UserModify(const RenderStyle &style) noexcept
  {
    return style.EffectiveInert() ? computed::UserModify::ReadOnly : style.UserModify();
  }
}
