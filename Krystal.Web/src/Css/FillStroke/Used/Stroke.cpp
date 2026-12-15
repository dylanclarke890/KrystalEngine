#include "Krystal.Web/Css/FillStroke/Used/Stroke.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"

namespace krys::web::css::used
{
  float StrokeWidth(const ComputedStyle &style, const SizeI &viewportSize) noexcept
  {
    // Without an explicit `stroke-color` there's no visible stroke, so the legacy text stroke (of width 0)
    // applies.
    if (!style.HasExplicitlySetStrokeColor())
    {
      return 0;
    }

    auto zoom = style.UsedZoomForLength();
    return krys::SwitchOn(
      style.StrokeWidth(),
      [&](const computed::StrokeWidth::Fixed &fixed) { return css::ToUsed<float>(fixed, zoom); },
      [&](const computed::StrokeWidth::Percentage &percentage)
      {
        // Percentages are of the scaled viewport size: the root mean square of its width and height.
        return percentage.Value * (viewportSize.Width() + viewportSize.Height()) / 200.0f;
      },
      [&](const computed::StrokeWidth::Calc &calc)
      {
        // FIXME: Percentages in calc() are of the viewport width, not the scaled viewport size.
        return css::ToUsed<float>(calc, static_cast<float>(viewportSize.Width()), zoom);
      });
  }

  PropertyId StrokeColorProperty(const ComputedStyle &style) noexcept
  {
    return style.HasExplicitlySetStrokeColor() ? PropertyId::StrokeColor : PropertyId::Color;
  }

  Colour StrokeColor(const ComputedStyle &style) noexcept
  {
    return style.ColorResolvingCurrentColor(StrokeColorProperty(style));
  }
}
