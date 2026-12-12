#include "Krystal.Web/Css/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Motion/Computed/MotionQueries.hpp"

namespace krys::web::css::computed
{
  bool HasTransform(const ComputedStyle &style) noexcept
  {
    return !style.Transform().IsNone() || HasOffsetPath(style);
  }

  bool HasTransformRelatedProperty(const ComputedStyle &style) noexcept
  {
    return HasTransform(style) || !style.Rotate().IsNone() || !style.Scale().IsNone()
           || !style.Translate().IsNone() || style.TransformStyle3D() == TransformStyle::Preserve3D
           || !style.Perspective().IsNone();
  }

  bool AffectsTransform(const ComputedStyle &style) noexcept
  {
    return HasTransform(style) || !style.Rotate().IsNone() || !style.Scale().IsNone()
           || !style.Translate().IsNone();
  }
}
