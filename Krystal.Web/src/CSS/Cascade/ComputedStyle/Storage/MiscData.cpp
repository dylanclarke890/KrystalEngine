#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/MiscData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  MiscData::MiscData() noexcept
      : BaselineShift(css::computed::InitialBaselineShift()), FloodColor(css::computed::InitialFloodColor()),
        FloodOpacity(css::computed::InitialFloodOpacity()),
        LightingColor(css::computed::InitialLightingColor())
  {
  }

  MiscData::MiscData(const MiscData &other) noexcept
      : RefCounted(), BaselineShift(other.BaselineShift), FloodColor(other.FloodColor),
        FloodOpacity(other.FloodOpacity), LightingColor(other.LightingColor)
  {
  }

  Ref<MiscData> MiscData::Create() noexcept
  {
    return AdoptRef(*new MiscData);
  }

  Ref<MiscData> MiscData::Copy() const noexcept
  {
    return AdoptRef(*new MiscData(*this));
  }

  bool MiscData::operator==(const MiscData &other) const noexcept
  {
    return BaselineShift == other.BaselineShift && FloodColor == other.FloodColor
           && FloodOpacity == other.FloodOpacity && LightingColor == other.LightingColor;
  }
}
