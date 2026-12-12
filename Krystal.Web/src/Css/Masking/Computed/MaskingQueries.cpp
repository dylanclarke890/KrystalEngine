#include "Krystal.Web/Css/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/Css/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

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
