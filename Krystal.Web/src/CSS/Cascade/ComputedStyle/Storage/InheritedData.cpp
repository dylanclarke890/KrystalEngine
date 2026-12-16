#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  InheritedData::InheritedData() noexcept : Color(css::computed::InitialColor())
  {
  }

  InheritedData::InheritedData(const InheritedData &other) noexcept : RefCounted(), Color(other.Color)
  {
  }

  Ref<InheritedData> InheritedData::Create() noexcept
  {
    return AdoptRef(*new InheritedData);
  }

  Ref<InheritedData> InheritedData::Copy() const noexcept
  {
    return AdoptRef(*new InheritedData(*this));
  }

  bool InheritedData::operator==(const InheritedData &other) const noexcept
  {
    return Color == other.Color;
  }
}
