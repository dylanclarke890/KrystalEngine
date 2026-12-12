#include "Krystal.Web/Css/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/Css/Motion/Computed/MotionQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasTransform(const RenderStyle &style) noexcept
  {
    return !style.Transform().IsNone() || HasOffsetPath(style);
  }

  bool HasTransformRelatedProperty(const RenderStyle &style) noexcept
  {
    return HasTransform(style) || !style.Rotate().IsNone() || !style.Scale().IsNone()
           || !style.Translate().IsNone() || style.TransformStyle3D() == TransformStyle::Preserve3D
           || !style.Perspective().IsNone();
  }

  bool AffectsTransform(const RenderStyle &style) noexcept
  {
    return HasTransform(style) || !style.Rotate().IsNone() || !style.Scale().IsNone()
           || !style.Translate().IsNone();
  }
}
