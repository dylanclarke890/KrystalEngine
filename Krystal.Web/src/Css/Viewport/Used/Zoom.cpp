#include "Krystal.Web/Css/Viewport/Used/Zoom.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::used
{
  int AdjustForAbsoluteZoom(int value, const RenderStyle &style) noexcept
  {
    double zoom = style.UsedZoom();
    if (zoom == 1)
    {
      return value;
    }
    // Converting to a length truncates when zooming in, so step away from zero first.
    if (zoom > 1)
    {
      value += value < 0 ? -1 : 1;
    }
    return RoundForImpreciseConversion<int>(value / zoom);
  }

  float AdjustFloatForAbsoluteZoom(float value, const RenderStyle &style) noexcept
  {
    return value / style.UsedZoom();
  }

  LayoutUnit AdjustLayoutUnitForAbsoluteZoom(LayoutUnit value, const RenderStyle &style) noexcept
  {
    return LayoutUnit(value / style.UsedZoom());
  }

  LayoutSize AdjustLayoutSizeForAbsoluteZoom(LayoutSize size, const RenderStyle &style) noexcept
  {
    auto zoom = style.UsedZoom();
    return {LayoutUnit(size.Width() / zoom), LayoutUnit(size.Height() / zoom)};
  }

  float ApplyZoom(float value, const RenderStyle &style) noexcept
  {
    return value * style.UsedZoom();
  }
}
