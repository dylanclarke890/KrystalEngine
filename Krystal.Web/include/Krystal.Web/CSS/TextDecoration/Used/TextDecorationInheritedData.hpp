#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"

namespace krys::web::css::used
{
  /// @brief The used values of CSS Text Decoration's properties that are passed on to descendants.
  struct TextDecorationInheritedData
  {
    /// @brief The lines drawn on the box's text: its own and those its ancestors propagate to it.
    computed::TextDecorationLine TextDecorationLineInEffect {computed::InitialTextDecorationLineInEffect()};

    KRYS_NODISCARD bool operator==(const TextDecorationInheritedData &) const noexcept = default;
  };
}
