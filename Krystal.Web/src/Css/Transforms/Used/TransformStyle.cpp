#include "Krystal.Web/Css/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::used
{
  computed::TransformStyle TransformStyle(const RenderStyle &style) noexcept
  {
    return style.TransformStyleForcedToFlat() ? computed::TransformStyle::Flat : style.TransformStyle3D();
  }

  bool Preserves3D(const RenderStyle &style) noexcept
  {
    return TransformStyle(style) == computed::TransformStyle::Preserve3D;
  }
}
