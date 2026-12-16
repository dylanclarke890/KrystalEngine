#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationStyle.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationThickness.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline Color InitialTextDecorationColor() noexcept
  {
    return keywords::Currentcolor {};
  }

  /// @brief The computed values of CSS Text Decoration's properties that aren't inherited.
  struct TextDecorationNonInheritedData
  {
    Color TextDecorationColor {InitialTextDecorationColor()};
    computed::TextDecorationLine TextDecorationLine {InitialTextDecorationLine()};
    computed::TextDecorationStyle TextDecorationStyle {InitialTextDecorationStyle()};
    computed::TextDecorationThickness TextDecorationThickness {InitialTextDecorationThickness()};

    KRYS_NODISCARD bool operator==(const TextDecorationNonInheritedData &) const noexcept = default;
  };
}
