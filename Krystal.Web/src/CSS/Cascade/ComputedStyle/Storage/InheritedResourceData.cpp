#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedResourceData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  InheritedResourceData::InheritedResourceData() noexcept
      : MarkerEnd(css::computed::InitialMarkerEnd()), MarkerMid(css::computed::InitialMarkerMid()),
        MarkerStart(css::computed::InitialMarkerStart())
  {
  }

  InheritedResourceData::InheritedResourceData(const InheritedResourceData &other) noexcept
      : RefCounted(), MarkerEnd(other.MarkerEnd), MarkerMid(other.MarkerMid), MarkerStart(other.MarkerStart)
  {
  }

  Ref<InheritedResourceData> InheritedResourceData::Create() noexcept
  {
    return AdoptRef(*new InheritedResourceData);
  }

  Ref<InheritedResourceData> InheritedResourceData::Copy() const noexcept
  {
    return AdoptRef(*new InheritedResourceData(*this));
  }

  bool InheritedResourceData::operator==(const InheritedResourceData &other) const noexcept
  {
    return MarkerEnd == other.MarkerEnd && MarkerMid == other.MarkerMid && MarkerStart == other.MarkerStart;
  }
}
