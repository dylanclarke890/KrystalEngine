#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

namespace krys::web::css
{
  void Inheritance::Inherit(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    style._rareInheritedData = parent._rareInheritedData;
    style._inheritedFlags = parent._inheritedFlags;
    style._inheritedData = parent._inheritedData;
    if (style._svgData.get() != parent._svgData.get())
    {
      style._svgData.Access().InheritFrom(*parent._svgData);
    }
  }

  void Inheritance::InheritFastPath(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    krys_debug_assert(!style._nonInheritedFlags.DisallowsInheritanceFastPath);
    style._inheritedFlags.Visibility = parent._inheritedFlags.Visibility;
    style._inheritedFlags.HasExplicitlySetColor = parent._inheritedFlags.HasExplicitlySetColor;
    style._inheritedData = parent._inheritedData;
  }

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
    if (style.UnicodeBidi() != parent.UnicodeBidi())
    {
      style._nonInheritedData.Access().RareData.Access().WritingModes.UnicodeBidi = parent.UnicodeBidi();
    }
  }

  void Inheritance::InheritColumnProperties(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    style._nonInheritedData.Access().RareData.Access().Multicol =
      parent._nonInheritedData->RareData->Multicol;
  }
}
