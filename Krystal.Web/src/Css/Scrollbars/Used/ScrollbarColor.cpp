#include "Krystal.Web/Css/Scrollbars/Used/ScrollbarColor.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::used
{
  Colour ScrollbarThumbColor(const RenderStyle &style) noexcept
  {
    auto colors = ScrollbarColor(style);
    return colors ? colors->ThumbColor : Colour {};
  }

  Colour ScrollbarTrackColor(const RenderStyle &style) noexcept
  {
    auto colors = ScrollbarColor(style);
    return colors ? colors->TrackColor : Colour {};
  }

  Maybe<web::ScrollbarColor> ScrollbarColor(const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(
      style.ScrollbarColor(), [](const keywords::Auto &) -> Maybe<web::ScrollbarColor> { return null; },
      [&](const auto &parts) -> Maybe<web::ScrollbarColor>
      {
        return web::ScrollbarColor {.ThumbColor = style.ColorResolvingCurrentColor(parts.Thumb),
                                    .TrackColor = style.ColorResolvingCurrentColor(parts.Track)};
      });
  }
}
