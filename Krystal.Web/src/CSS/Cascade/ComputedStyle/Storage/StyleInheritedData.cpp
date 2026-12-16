#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleInheritedData::StyleInheritedData() noexcept
      : BorderSpacing(css::computed::InitialBorderSpacing()), Color(css::computed::InitialColor()),
        LineHeight(css::computed::InitialLineHeight()), FontData(StyleFontData::Create())
  {
  }

  StyleInheritedData::StyleInheritedData(const StyleInheritedData &other) noexcept
      : RefCounted(), BorderSpacing(other.BorderSpacing), Color(other.Color), LineHeight(other.LineHeight),
        FontData(other.FontData)
  {
  }

  Ref<StyleInheritedData> StyleInheritedData::Create() noexcept
  {
    return AdoptRef(*new StyleInheritedData);
  }

  Ref<StyleInheritedData> StyleInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new StyleInheritedData(*this));
  }

  bool StyleInheritedData::operator==(const StyleInheritedData &other) const noexcept
  {
    return BorderSpacing == other.BorderSpacing && Color == other.Color && LineHeight == other.LineHeight
           && FontData == other.FontData;
  }

  bool StyleInheritedData::InheritedEqualFastPath(const StyleInheritedData &other) const noexcept
  {
    return Color == other.Color;
  }

  bool StyleInheritedData::InheritedEqual(const StyleInheritedData &other) const noexcept
  {
    return BorderSpacing == other.BorderSpacing && LineHeight == other.LineHeight
           && FontData == other.FontData;
  }

  void StyleInheritedData::InheritFromFastPath(const StyleInheritedData &other) noexcept
  {
    Color = other.Color;
  }
}
