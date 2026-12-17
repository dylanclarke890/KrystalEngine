#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Images/Computed/ObjectFit.hpp"
#include "Krystal.Web/CSS/Images/Computed/ObjectPosition.hpp"

namespace krys::web::css::computed
{
  struct ImagesNonInheritedData
  {
    computed::ObjectFit ObjectFit {InitialObjectFit()};
    computed::ObjectPosition ObjectPosition {InitialObjectPosition()};

    KRYS_NODISCARD bool operator==(const ImagesNonInheritedData &) const noexcept = default;
  };
}
