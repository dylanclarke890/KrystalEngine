#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexBasis.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexDirection.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexGrow.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexShrink.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexWrap.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Flexible Box Layout's properties, none of which are inherited.
  struct FlexboxNonInheritedData
  {
    computed::FlexBasis FlexBasis {InitialFlexBasis()};
    computed::FlexDirection FlexDirection {InitialFlexDirection()};
    computed::FlexGrow FlexGrow {InitialFlexGrow()};
    computed::FlexShrink FlexShrink {InitialFlexShrink()};
    computed::FlexWrap FlexWrap {InitialFlexWrap()};

    KRYS_NODISCARD bool operator==(const FlexboxNonInheritedData &) const noexcept = default;
  };
}
