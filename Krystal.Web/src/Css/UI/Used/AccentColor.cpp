#include "Krystal.Web/Css/UI/Used/AccentColor.hpp"
#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Color/Specified/Types/KeywordColor.hpp"

namespace krys::web::css::used
{
  Colour AccentColor(const ComputedStyle &style, ColorOptions options) noexcept
  {
    return krys::SwitchOn(
      style.AccentColor(), [](const keywords::Auto &) -> Colour { return {}; },
      [&](const computed::Color &color) -> Colour
      {
        auto accent = style.ColorResolvingCurrentColor(color);
        if (!accent.IsOpaque())
        {
          accent = BlendSourceOver(specified::ColorFromKeyword(KeywordId::Canvas, options), accent);
        }
        return accent;
      });
  }
}
