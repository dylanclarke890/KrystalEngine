#include "Krystal.Web/Css/Backgrounds/Computed/BackgroundsQueries.hpp"
#include "Krystal.Web/Css/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasBackground(const RenderStyle &style) noexcept
  {
    return style.ColorResolvingCurrentColor(PropertyId::BackgroundColor).IsVisible()
           || HasBackgroundImage(style);
  }

  bool HasBackgroundImage(const RenderStyle &style) noexcept
  {
    return HasImageInAnyLayer(style.BackgroundLayers());
  }
}
