#include "Krystal.Web/Css/Contain/Used/Contain.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  computed::Contain Contain(computed::Contain contain, computed::ContainerType containerType) noexcept
  {
    switch (containerType)
    {
      case computed::ContainerType::Normal: break;
      // `size` and `inline-size` apply style containment, and size containment in their axes.
      case computed::ContainerType::Size:
        contain.Add({computed::ContainValue::Style, computed::ContainValue::Size});
        break;
      case computed::ContainerType::InlineSize:
        contain.Add({computed::ContainValue::Style, computed::ContainValue::InlineSize});
        break;
    }
    return contain;
  }

  computed::Contain Contain(const ComputedStyle &style) noexcept
  {
    return Contain(style.Contain(), style.ContainerType());
  }
}
