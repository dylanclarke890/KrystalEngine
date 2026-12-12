#include "Krystal.Web/Css/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/Css/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasMask(const RenderStyle &style) noexcept
  {
    return HasPositionedMask(style) || !style.MaskBorderSource().IsNone();
  }

  bool HasPositionedMask(const RenderStyle &style) noexcept
  {
    return HasImageInAnyLayer(style.MaskLayers());
  }
}
