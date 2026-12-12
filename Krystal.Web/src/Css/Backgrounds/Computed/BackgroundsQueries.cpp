#include "Krystal.Web/Css/Backgrounds/Computed/BackgroundsQueries.hpp"
#include "Krystal.Web/Css/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css::computed
{
  bool HasBackground(const ComputedStyle &style) noexcept
  {
    return style.ColorResolvingCurrentColor(PropertyId::BackgroundColor).IsVisible()
           || HasBackgroundImage(style);
  }

  bool HasBackgroundImage(const ComputedStyle &style) noexcept
  {
    return HasImageInAnyLayer(style.BackgroundLayers());
  }
}
