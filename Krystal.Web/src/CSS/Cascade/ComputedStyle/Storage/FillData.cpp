#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/FillData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  FillData::FillData() noexcept
      : Fill(css::computed::InitialFill()), FillOpacity(css::computed::InitialFillOpacity())
  {
  }

  FillData::FillData(const FillData &other) noexcept
      : RefCounted(), Fill(other.Fill), FillOpacity(other.FillOpacity)
  {
  }

  Ref<FillData> FillData::Create() noexcept
  {
    return AdoptRef(*new FillData);
  }

  Ref<FillData> FillData::Copy() const noexcept
  {
    return AdoptRef(*new FillData(*this));
  }

  bool FillData::operator==(const FillData &other) const noexcept
  {
    return Fill == other.Fill && FillOpacity == other.FillOpacity;
  }
}
