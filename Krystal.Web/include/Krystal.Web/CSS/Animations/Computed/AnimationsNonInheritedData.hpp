#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Animations/Computed/Animations.hpp"

namespace krys::web::css::computed
{
  struct AnimationsNonInheritedData
  {
    computed::Animations Animations {keywords::None {}};

    KRYS_NODISCARD bool operator==(const AnimationsNonInheritedData &) const noexcept = default;
  };
}
