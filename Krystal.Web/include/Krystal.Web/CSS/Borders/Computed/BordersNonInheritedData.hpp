#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImage.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageRepeat.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageSlice.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageSource.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderImageWidth.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderSide.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BoxShadow.hpp"
#include "Krystal.Web/CSS/Borders/Computed/CornerShapeValue.hpp"
#include "Krystal.Web/Graphics/Geometry/RectCorners.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline Color InitialBorderTopColor() noexcept
  {
    return keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr BorderStyle InitialBorderTopStyle() noexcept
  {
    return BorderStyle::None;
  }

  KRYS_NODISCARD constexpr LineWidth InitialBorderTopWidth() noexcept
  {
    return keywords::Medium {};
  }

  KRYS_NODISCARD inline Color InitialBorderRightColor() noexcept
  {
    return keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr BorderStyle InitialBorderRightStyle() noexcept
  {
    return BorderStyle::None;
  }

  KRYS_NODISCARD constexpr LineWidth InitialBorderRightWidth() noexcept
  {
    return keywords::Medium {};
  }

  KRYS_NODISCARD inline Color InitialBorderBottomColor() noexcept
  {
    return keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr BorderStyle InitialBorderBottomStyle() noexcept
  {
    return BorderStyle::None;
  }

  KRYS_NODISCARD constexpr LineWidth InitialBorderBottomWidth() noexcept
  {
    return keywords::Medium {};
  }

  KRYS_NODISCARD inline Color InitialBorderLeftColor() noexcept
  {
    return keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr BorderStyle InitialBorderLeftStyle() noexcept
  {
    return BorderStyle::None;
  }

  KRYS_NODISCARD constexpr LineWidth InitialBorderLeftWidth() noexcept
  {
    return keywords::Medium {};
  }

  /// @brief The computed values of CSS Borders and Box Decorations' properties, none of which are inherited.
  struct BordersNonInheritedData
  {
    // A side's own defaults are its properties' initial values.
    BorderSide BorderTop {};
    BorderSide BorderRight {};
    BorderSide BorderBottom {};
    BorderSide BorderLeft {};
    BorderRadius BorderRadii {InitialBorderTopLeftRadius()};
    RectCorners<CornerShapeValue> CornerShapes {InitialCornerTopLeftShape()};
    computed::BorderImage BorderImage {InitialBorderImageSource(), InitialBorderImageSlice(),
                                       InitialBorderImageWidth(), InitialBorderImageOutset(),
                                       InitialBorderImageRepeat()};
    computed::BoxShadow BoxShadow {InitialBoxShadow()};

    KRYS_NODISCARD bool operator==(const BordersNonInheritedData &) const noexcept = default;
  };
}
