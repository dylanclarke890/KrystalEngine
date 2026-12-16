#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  InheritedData::InheritedData() noexcept
      : Color(css::computed::InitialColor()), LineHeight(css::computed::InitialLineHeight()),
        FontData(computed::FontData::Create())
  {
  }

  InheritedData::InheritedData(const InheritedData &other) noexcept
      : RefCounted(), Color(other.Color), LineHeight(other.LineHeight), FontData(other.FontData)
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
    return Color == other.Color && LineHeight == other.LineHeight && FontData == other.FontData;
  }

  bool InheritedData::InheritedEqualFastPath(const InheritedData &other) const noexcept
  {
    return Color == other.Color;
  }

  bool InheritedData::InheritedEqual(const InheritedData &other) const noexcept
  {
    return LineHeight == other.LineHeight && FontData == other.FontData;
  }

  void InheritedData::InheritFromFastPath(const InheritedData &other) noexcept
  {
    Color = other.Color;
  }
}
