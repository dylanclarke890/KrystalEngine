#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/TransformData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  TransformData::TransformData() noexcept
      : Transform(css::computed::InitialTransform()),
        TransformBox(ToUnderlying(css::computed::InitialTransformBox())),
        Origin(css::computed::InitialTransformOrigin())
  {
  }

  TransformData::TransformData(const TransformData &other) noexcept
      : RefCounted(), Transform(other.Transform), TransformBox(other.TransformBox), Origin(other.Origin)
  {
  }

  Ref<TransformData> TransformData::Create() noexcept
  {
    return AdoptRef(*new TransformData);
  }

  Ref<TransformData> TransformData::Copy() const noexcept
  {
    return AdoptRef(*new TransformData(*this));
  }

  bool TransformData::operator==(const TransformData &other) const noexcept
  {
    return Transform == other.Transform && TransformBox == other.TransformBox && Origin == other.Origin;
  }
}
