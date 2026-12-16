#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StrokeData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  StrokeData::StrokeData() noexcept
      : Stroke(css::computed::InitialStroke()), StrokeDashArray(css::computed::InitialStrokeDashArray()),
        StrokeDashOffset(css::computed::InitialStrokeDashOffset()),
        StrokeOpacity(css::computed::InitialStrokeOpacity())
  {
  }

  StrokeData::StrokeData(const StrokeData &other) noexcept
      : RefCounted(), Stroke(other.Stroke), StrokeDashArray(other.StrokeDashArray),
        StrokeDashOffset(other.StrokeDashOffset), StrokeOpacity(other.StrokeOpacity)
  {
  }

  Ref<StrokeData> StrokeData::Create() noexcept
  {
    return AdoptRef(*new StrokeData);
  }

  Ref<StrokeData> StrokeData::Copy() const noexcept
  {
    return AdoptRef(*new StrokeData(*this));
  }

  bool StrokeData::operator==(const StrokeData &other) const noexcept
  {
    return Stroke == other.Stroke && StrokeDashArray == other.StrokeDashArray
           && StrokeDashOffset == other.StrokeDashOffset && StrokeOpacity == other.StrokeOpacity;
  }
}
