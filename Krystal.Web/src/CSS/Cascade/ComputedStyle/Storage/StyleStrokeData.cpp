#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleStrokeData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleStrokeData::StyleStrokeData() noexcept
      : Stroke(css::computed::InitialStroke()), StrokeDashArray(css::computed::InitialStrokeDashArray()),
        StrokeDashOffset(css::computed::InitialStrokeDashOffset()),
        StrokeOpacity(css::computed::InitialStrokeOpacity())
  {
  }

  StyleStrokeData::StyleStrokeData(const StyleStrokeData &other) noexcept
      : RefCounted(), Stroke(other.Stroke), StrokeDashArray(other.StrokeDashArray),
        StrokeDashOffset(other.StrokeDashOffset), StrokeOpacity(other.StrokeOpacity)
  {
  }

  Ref<StyleStrokeData> StyleStrokeData::Create() noexcept
  {
    return AdoptRef(*new StyleStrokeData);
  }

  Ref<StyleStrokeData> StyleStrokeData::Copy() const noexcept
  {
    return AdoptRef(*new StyleStrokeData(*this));
  }

  bool StyleStrokeData::operator==(const StyleStrokeData &other) const noexcept
  {
    return Stroke == other.Stroke && StrokeDashArray == other.StrokeDashArray
           && StrokeDashOffset == other.StrokeDashOffset && StrokeOpacity == other.StrokeOpacity;
  }
}
