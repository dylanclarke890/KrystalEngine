#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleFillData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleFillData::StyleFillData() noexcept
      : Fill(css::computed::InitialFill()), FillOpacity(css::computed::InitialFillOpacity())
  {
  }

  StyleFillData::StyleFillData(const StyleFillData &other) noexcept
      : RefCounted(), Fill(other.Fill), FillOpacity(other.FillOpacity)
  {
  }

  Ref<StyleFillData> StyleFillData::Create() noexcept
  {
    return AdoptRef(*new StyleFillData);
  }

  Ref<StyleFillData> StyleFillData::Copy() const noexcept
  {
    return AdoptRef(*new StyleFillData(*this));
  }

  bool StyleFillData::operator==(const StyleFillData &other) const noexcept
  {
    return Fill == other.Fill && FillOpacity == other.FillOpacity;
  }
}
