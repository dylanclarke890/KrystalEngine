#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/CSS/Color/Computed/ColorOrAuto.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-accent-color
  struct AccentColor : ColorOrAuto
  {
    using ColorOrAuto::ColorOrAuto;

    explicit AccentColor(ColorOrAuto value) noexcept : ColorOrAuto {krys::move(value)}
    {
    }
  };

  KRYS_NODISCARD inline AccentColor InitialAccentColor() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::AccentColor> : Blend<computed::ColorOrAuto>
  {
    KRYS_NODISCARD computed::AccentColor operator()(const computed::AccentColor &a,
                                                    const computed::AccentColor &b,
                                                    const lerp::Context &context) noexcept
    {
      return computed::AccentColor {Blend<computed::ColorOrAuto>::operator()(a, b, context)};
    }
  };
}
