#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"

namespace krys::web::css::used
{
  struct TextDecorationInheritedData
  {
    computed::TextDecorationLine TextDecorationLineInEffect {computed::InitialTextDecorationLineInEffect()};

    KRYS_NODISCARD bool operator==(const TextDecorationInheritedData &) const noexcept = default;
  };
}
