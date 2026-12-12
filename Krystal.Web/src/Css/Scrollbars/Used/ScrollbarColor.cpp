#include "Krystal.Web/Css/Scrollbars/Used/ScrollbarColor.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::used
{
  Colour ScrollbarThumbColor(const ComputedStyle &style) noexcept
  {
    auto colors = ScrollbarColor(style);
    return colors ? colors->ThumbColor : Colour {};
  }

  Colour ScrollbarTrackColor(const ComputedStyle &style) noexcept
  {
    auto colors = ScrollbarColor(style);
    return colors ? colors->TrackColor : Colour {};
  }

  Maybe<web::ScrollbarColor> ScrollbarColor(const ComputedStyle &style) noexcept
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
