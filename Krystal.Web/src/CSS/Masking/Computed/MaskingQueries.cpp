#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasMask(const ComputedStyle &style) noexcept
  {
    return HasPositionedMask(style) || !style.MaskBorderSource().IsNone();
  }

  bool HasPositionedMask(const ComputedStyle &style) noexcept
  {
    return HasImageInAnyLayer(style.MaskLayers());
  }
}
