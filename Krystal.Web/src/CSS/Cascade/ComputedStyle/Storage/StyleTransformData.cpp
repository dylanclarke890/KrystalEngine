#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleTransformData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleTransformData::StyleTransformData() noexcept
      : Transform(css::computed::InitialTransform()),
        TransformBox(ToUnderlying(css::computed::InitialTransformBox())),
        Origin(css::computed::InitialTransformOrigin())
  {
  }

  StyleTransformData::StyleTransformData(const StyleTransformData &other) noexcept
      : RefCounted(), Transform(other.Transform), TransformBox(other.TransformBox), Origin(other.Origin)
  {
  }

  Ref<StyleTransformData> StyleTransformData::Create() noexcept
  {
    return AdoptRef(*new StyleTransformData);
  }

  Ref<StyleTransformData> StyleTransformData::Copy() const noexcept
  {
    return AdoptRef(*new StyleTransformData(*this));
  }

  bool StyleTransformData::operator==(const StyleTransformData &other) const noexcept
  {
    return Transform == other.Transform && TransformBox == other.TransformBox && Origin == other.Origin;
  }
}
