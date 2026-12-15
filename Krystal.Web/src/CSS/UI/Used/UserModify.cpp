#include "Krystal.Web/CSS/UI/Used/UserModify.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  computed::UserModify UserModify(const ComputedStyle &style) noexcept
  {
    return style.EffectiveInert() ? computed::UserModify::ReadOnly : style.UserModify();
  }
}
