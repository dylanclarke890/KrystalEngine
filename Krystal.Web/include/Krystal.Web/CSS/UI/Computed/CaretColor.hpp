#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/CSS/Color/Computed/ColorOrAuto.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-caret-color
  struct CaretColor : ColorOrAuto
  {
    using ColorOrAuto::ColorOrAuto;

    explicit CaretColor(ColorOrAuto value) noexcept : ColorOrAuto {krys::move(value)}
    {
    }
  };

  KRYS_NODISCARD inline CaretColor InitialCaretColor() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::CaretColor> : Blend<computed::ColorOrAuto>
  {
    KRYS_NODISCARD computed::CaretColor operator()(const computed::CaretColor &a,
                                                   const computed::CaretColor &b,
                                                   const lerp::Context &context) noexcept
    {
      return computed::CaretColor {Blend<computed::ColorOrAuto>::operator()(a, b, context)};
    }
  };
}
