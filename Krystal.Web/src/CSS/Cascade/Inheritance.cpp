#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

namespace krys::web::css
{
  void Inheritance::Inherit(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    style._inheritedData = parent._inheritedData;
    style._inheritedFlags = parent._inheritedFlags;
    style._color = parent._color;
  }

  void Inheritance::InheritFastPath(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    krys_debug_assert(!style._nonInheritedFlags.DisallowsInheritanceFastPath);
    style._inheritedFlags.Visibility = parent._inheritedFlags.Visibility;
    style._inheritedFlags.HasExplicitlySetColor = parent._inheritedFlags.HasExplicitlySetColor;
    style._color = parent._color;
  }

  void Inheritance::InheritIgnoringCustomProperties(ComputedStyle &style,
                                                    const ComputedStyle &parent) noexcept
  {
    auto customProperties = style._inheritedData->CustomProperties;
    Inherit(style, parent);
    if (style._inheritedData->CustomProperties != customProperties)
    {
      style._inheritedData.Access().CustomProperties = krys::move(customProperties);
    }
  }

  void Inheritance::InheritUnicodeBidi(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    if (style.UnicodeBidi() != parent.UnicodeBidi())
    {
      style.MutableWritingModesNonInheritedData().UnicodeBidi = parent.UnicodeBidi();
    }
  }

  void Inheritance::InheritColumnProperties(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    style.MutableMulticolNonInheritedData() = parent.MulticolNonInheritedData();
  }
}
