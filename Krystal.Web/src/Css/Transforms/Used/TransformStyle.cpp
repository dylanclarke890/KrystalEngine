#include "Krystal.Web/Css/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  computed::TransformStyle TransformStyle(const ComputedStyle &style) noexcept
  {
    return style.TransformStyleForcedToFlat() ? computed::TransformStyle::Flat : style.TransformStyle3D();
  }

  bool Preserves3D(const ComputedStyle &style) noexcept
  {
    return TransformStyle(style) == computed::TransformStyle::Preserve3D;
  }
}
