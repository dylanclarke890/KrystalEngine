#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief Flat rather than holding a `<blend-mode>`, so that it stays a keyword property.
  /// @grammar <'mix-blend-mode'> = <blend-mode> | plus-lighter
  /// @grammar <blend-mode> = normal | darken | multiply | color-burn | lighten | screen | color-dodge | overlay | soft-light | hard-light | difference | exclusion | hue | saturation | color | luminosity
  /// @see https://drafts.csswg.org/compositing-2/#propdef-mix-blend-mode
  struct MixBlendMode
      : OneOf<keywords::Normal, keywords::Darken, keywords::Multiply, keywords::ColorBurn, keywords::Lighten,
              keywords::Screen, keywords::ColorDodge, keywords::Overlay, keywords::SoftLight,
              keywords::HardLight, keywords::Difference, keywords::Exclusion, keywords::Hue,
              keywords::Saturation, keywords::Color, keywords::Luminosity, keywords::PlusLighter>
  {
    using OneOf::OneOf;
  };
}
