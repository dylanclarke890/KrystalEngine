#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <blend-mode> = normal | multiply | screen | overlay | darken | lighten | color-dodge | color-burn |
  //                hard-light | soft-light | difference | exclusion | hue | saturation | color | luminosity
  // https://drafts.csswg.org/compositing-1/#ltblendmodegt
  using BackgroundBlendMode =
    Variant<keywords::Normal, keywords::Multiply, keywords::Screen, keywords::Overlay, keywords::Darken,
            keywords::Lighten, keywords::ColorDodge, keywords::ColorBurn, keywords::HardLight,
            keywords::SoftLight, keywords::Difference, keywords::Exclusion, keywords::Hue,
            keywords::Saturation, keywords::Color, keywords::Luminosity>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::BackgroundBlendMode> = true;

  // Instantiated in BackgroundBlendMode.cpp.
  extern template struct SpecifiedType<CommaSeparatedList<specified::BackgroundBlendMode>>;
}
