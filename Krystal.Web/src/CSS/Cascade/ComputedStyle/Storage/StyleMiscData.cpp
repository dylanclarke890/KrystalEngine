#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleMiscData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleMiscData::StyleMiscData() noexcept
      : BaselineShift(css::computed::InitialBaselineShift()), FloodColor(css::computed::InitialFloodColor()),
        FloodOpacity(css::computed::InitialFloodOpacity()),
        LightingColor(css::computed::InitialLightingColor())
  {
  }

  StyleMiscData::StyleMiscData(const StyleMiscData &other) noexcept
      : RefCounted(), BaselineShift(other.BaselineShift), FloodColor(other.FloodColor),
        FloodOpacity(other.FloodOpacity), LightingColor(other.LightingColor)
  {
  }

  Ref<StyleMiscData> StyleMiscData::Create() noexcept
  {
    return AdoptRef(*new StyleMiscData);
  }

  Ref<StyleMiscData> StyleMiscData::Copy() const noexcept
  {
    return AdoptRef(*new StyleMiscData(*this));
  }

  bool StyleMiscData::operator==(const StyleMiscData &other) const noexcept
  {
    return BaselineShift == other.BaselineShift && FloodColor == other.FloodColor
           && FloodOpacity == other.FloodOpacity && LightingColor == other.LightingColor;
  }
}
