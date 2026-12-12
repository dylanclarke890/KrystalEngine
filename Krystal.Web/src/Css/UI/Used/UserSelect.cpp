#include "Krystal.Web/Css/UI/Used/UserSelect.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::used
{
  computed::UserSelect UserSelect(const RenderStyle &style) noexcept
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
