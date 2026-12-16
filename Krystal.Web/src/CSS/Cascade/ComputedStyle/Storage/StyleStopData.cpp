#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleStopData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleStopData::StyleStopData() noexcept
      : StopColor(css::computed::InitialStopColor()), StopOpacity(css::computed::InitialStopOpacity())
  {
  }

  StyleStopData::StyleStopData(const StyleStopData &other) noexcept
      : RefCounted(), StopColor(other.StopColor), StopOpacity(other.StopOpacity)
  {
  }

  Ref<StyleStopData> StyleStopData::Create() noexcept
  {
    return AdoptRef(*new StyleStopData);
  }

  Ref<StyleStopData> StyleStopData::Copy() const noexcept
  {
    return AdoptRef(*new StyleStopData(*this));
  }

  bool StyleStopData::operator==(const StyleStopData &other) const noexcept
  {
    return StopColor == other.StopColor && StopOpacity == other.StopOpacity;
  }
}
