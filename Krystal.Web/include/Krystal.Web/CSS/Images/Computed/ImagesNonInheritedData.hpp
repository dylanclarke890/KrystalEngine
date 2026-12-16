#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Images/Computed/ObjectFit.hpp"
#include "Krystal.Web/CSS/Images/Computed/ObjectPosition.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Images' properties that aren't inherited.
  struct ImagesNonInheritedData
  {
    computed::ObjectFit ObjectFit {InitialObjectFit()};
    computed::ObjectPosition ObjectPosition {InitialObjectPosition()};

    KRYS_NODISCARD bool operator==(const ImagesNonInheritedData &) const noexcept = default;
  };
}
