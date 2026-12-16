#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StopData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  StopData::StopData() noexcept
      : StopColor(css::computed::InitialStopColor()), StopOpacity(css::computed::InitialStopOpacity())
  {
  }

  StopData::StopData(const StopData &other) noexcept
      : RefCounted(), StopColor(other.StopColor), StopOpacity(other.StopOpacity)
  {
  }

  Ref<StopData> StopData::Create() noexcept
  {
    return AdoptRef(*new StopData);
  }

  Ref<StopData> StopData::Copy() const noexcept
  {
    return AdoptRef(*new StopData(*this));
  }

  bool StopData::operator==(const StopData &other) const noexcept
  {
    return StopColor == other.StopColor && StopOpacity == other.StopOpacity;
  }
}
