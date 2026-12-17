#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Animations/Computed/Animations.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Animations' properties, none of which are inherited.
  struct AnimationsNonInheritedData
  {
    computed::Animations Animations {keywords::None {}};

    KRYS_NODISCARD bool operator==(const AnimationsNonInheritedData &) const noexcept = default;
  };
}
