#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"

namespace krys::web::css::used
{
  namespace
  {
    /// @brief Whether a grouping property flattens the box's children into its plane.
    /// @see https://drafts.csswg.org/css-transforms-2/#grouping-property-values
    KRYS_NODISCARD bool IsForcedToFlat(const ComputedStyle &style) noexcept
    {
      return style.OverflowX() != computed::Overflow::Visible
             || style.OverflowY() != computed::Overflow::Visible || !style.Opacity().IsOpaque()
             || !style.Clip().IsAuto() || !style.ClipPath().IsNone() || !style.Filter().IsNone()
             || style.Isolation() != computed::Isolation::Auto || computed::HasMask(style)
             || !style.BackdropFilter().IsNone() || style.MixBlendMode() != computed::MixBlendMode::Normal;
    }
  }

  computed::TransformStyle TransformStyle(const ComputedStyle &style) noexcept
  {
    auto value = style.TransformStyle3D();
    return value == computed::TransformStyle::Preserve3D && IsForcedToFlat(style)
             ? computed::TransformStyle::Flat
             : value;
  }

  bool Preserves3D(const ComputedStyle &style) noexcept
  {
    return TransformStyle(style) == computed::TransformStyle::Preserve3D;
  }
}
