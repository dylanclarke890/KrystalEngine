#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageRendering.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Images' inherited properties.
  struct ImagesInheritedData
  {
    computed::ImageOrientation ImageOrientation {InitialImageOrientation()};
    computed::ImageRendering ImageRendering {InitialImageRendering()};

    KRYS_NODISCARD bool operator==(const ImagesInheritedData &) const noexcept = default;
  };
}
