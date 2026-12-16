#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeImageThreshold.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeMargin.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapeOutside.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Shapes' properties, none of which are inherited.
  struct ShapesNonInheritedData
  {
    computed::ShapeImageThreshold ShapeImageThreshold {InitialShapeImageThreshold()};
    computed::ShapeMargin ShapeMargin {InitialShapeMargin()};
    computed::ShapeOutside ShapeOutside {InitialShapeOutside()};

    KRYS_NODISCARD bool operator==(const ShapesNonInheritedData &) const noexcept = default;
  };
}
