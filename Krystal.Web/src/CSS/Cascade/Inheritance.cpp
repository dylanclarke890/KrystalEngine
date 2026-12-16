#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

namespace krys::web::css
{
  void Inheritance::Inherit(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    style._rareInheritedData = parent._rareInheritedData;
    style._inheritedFlags = parent._inheritedFlags;
    style._inheritedData = parent._inheritedData;
    if (style._svgStyle.get() != parent._svgStyle.get())
    {
      style._svgStyle.Access().InheritFrom(*parent._svgStyle);
    }
  }

  void Inheritance::InheritFastPath(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    krys_debug_assert(!style._nonInheritedFlags.DisallowsInheritanceFastPath);
    style._inheritedFlags.Visibility = parent._inheritedFlags.Visibility;
    style._inheritedFlags.HasExplicitlySetColor = parent._inheritedFlags.HasExplicitlySetColor;
    if (style._inheritedData.get() != parent._inheritedData.get())
    {
      // Sharing the parent's group saves memory when the rest of it is the same.
      if (style._inheritedData->InheritedEqual(*parent._inheritedData))
      {
        style._inheritedData = parent._inheritedData;
      }
      else
      {
        style._inheritedData.Access().InheritFromFastPath(*parent._inheritedData);
      }
    }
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
    style._nonInheritedFlags.UnicodeBidi = parent._nonInheritedFlags.UnicodeBidi;
  }

  void Inheritance::InheritColumnProperties(ComputedStyle &style, const ComputedStyle &parent) noexcept
  {
    style._nonInheritedData.Access().MiscData.Access().MultiCol =
      parent._nonInheritedData->MiscData->MultiCol;
  }
}
