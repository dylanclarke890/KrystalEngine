#include "Krystal.Web/Css/Cascade/Inheritance.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

namespace krys::web::css
{
  void Inheritance::InheritIgnoringCustomProperties(ComputedStyle &style,
                                                    const ComputedStyle &parent) noexcept
  {
    auto customProperties = style._rareInheritedData->CustomProperties;
    Inherit(style, parent);
    if (style._rareInheritedData->CustomProperties != customProperties)
    {
      style._rareInheritedData.Access().CustomProperties = krys::move(customProperties);
    }
  }

  void Inheritance::InheritUnicodeBidi(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    style._nonInheritedFlags.UnicodeBidi = parent._nonInheritedFlags.UnicodeBidi;
  }

  void Inheritance::InheritColumnProperties(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    style._nonInheritedData.Access().MiscData.Access().MultiCol =
      parent._nonInheritedData->MiscData->MultiCol;
  }
}
