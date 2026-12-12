#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'mix-blend-mode'> = normal | multiply | screen | overlay | darken | lighten | color-dodge | color-burn |
  // hard-light | soft-light | difference | exclusion | hue | saturation | color | luminosity | plus-darker |
  // plus-lighter
  // https://www.w3.org/TR/compositing-1/#propdef-mix-blend-mode
  using MixBlendMode = Variant<keywords::Normal, keywords::Multiply, keywords::Screen, keywords::Overlay,
                               keywords::Darken, keywords::Lighten, keywords::ColorDodge, keywords::ColorBurn,
                               keywords::HardLight, keywords::SoftLight, keywords::Difference,
                               keywords::Exclusion, keywords::Hue, keywords::Saturation, keywords::Color,
                               keywords::Luminosity, keywords::PlusDarker, keywords::PlusLighter>;
}
