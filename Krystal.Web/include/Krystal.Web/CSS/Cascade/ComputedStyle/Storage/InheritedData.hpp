#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"

namespace krys::web::css::computed
{
  struct InheritedData
  {
    Colour Color {InitialColor()};

    KRYS_NODISCARD bool operator==(const InheritedData &) const noexcept = default;
  };
}
