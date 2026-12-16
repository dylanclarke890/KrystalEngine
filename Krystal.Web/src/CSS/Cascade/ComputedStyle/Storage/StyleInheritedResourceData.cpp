#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleInheritedResourceData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleInheritedResourceData::StyleInheritedResourceData() noexcept
      : MarkerEnd(css::computed::InitialMarkerEnd()), MarkerMid(css::computed::InitialMarkerMid()),
        MarkerStart(css::computed::InitialMarkerStart())
  {
  }

  StyleInheritedResourceData::StyleInheritedResourceData(const StyleInheritedResourceData &other) noexcept
      : RefCounted(), MarkerEnd(other.MarkerEnd), MarkerMid(other.MarkerMid), MarkerStart(other.MarkerStart)
  {
  }

  Ref<StyleInheritedResourceData> StyleInheritedResourceData::Create() noexcept
  {
    return AdoptRef(*new StyleInheritedResourceData);
  }

  Ref<StyleInheritedResourceData> StyleInheritedResourceData::Copy() const noexcept
  {
    return AdoptRef(*new StyleInheritedResourceData(*this));
  }

  bool StyleInheritedResourceData::operator==(const StyleInheritedResourceData &other) const noexcept
  {
    return MarkerEnd == other.MarkerEnd && MarkerMid == other.MarkerMid && MarkerStart == other.MarkerStart;
  }
}
