#include "Krystal.Web/CSS/UI/Used/UserSelect.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  computed::UserSelect UserSelect(const ComputedStyle &style) noexcept
  {
    if (style.EffectiveInert())
    {
      return computed::UserSelect::None;
    }
    auto value = style.UserSelect();
    if (style.UserModify() != computed::UserModify::ReadOnly
        && style.UserDrag() != computed::UserDrag::Element && value == computed::UserSelect::None)
    {
      return computed::UserSelect::Text;
    }
    return value;
  }
}
