#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapAlign.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapStop.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapType.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Scroll Snap's properties, none of which are inherited.
  struct ScrollSnapNonInheritedData
  {
    ScrollMarginBox ScrollMargin {InitialScrollMarginTop()};
    ScrollPaddingBox ScrollPadding {InitialScrollPaddingTop()};
    computed::ScrollSnapAlign ScrollSnapAlign {InitialScrollSnapAlign()};
    computed::ScrollSnapStop ScrollSnapStop {InitialScrollSnapStop()};
    computed::ScrollSnapType ScrollSnapType {InitialScrollSnapType()};

    KRYS_NODISCARD bool operator==(const ScrollSnapNonInheritedData &) const noexcept = default;
  };
}
