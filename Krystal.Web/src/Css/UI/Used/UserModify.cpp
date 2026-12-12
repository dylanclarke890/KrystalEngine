#include "Krystal.Web/Css/UI/Used/UserModify.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  computed::UserModify UserModify(const ComputedStyle &style) noexcept
  {
    return style.EffectiveInert() ? computed::UserModify::ReadOnly : style.UserModify();
  }
}
