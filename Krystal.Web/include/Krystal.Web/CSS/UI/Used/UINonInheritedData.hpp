#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/UI/Computed/Appearance.hpp"

namespace krys::web::css::used
{
  struct UINonInheritedData
  {
    computed::Appearance Appearance {computed::InitialAppearance()};

    KRYS_NODISCARD bool operator==(const UINonInheritedData &) const noexcept = default;
  };
}
