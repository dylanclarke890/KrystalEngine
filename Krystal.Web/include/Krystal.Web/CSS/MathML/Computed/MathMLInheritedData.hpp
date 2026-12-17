#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathShift.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathStyle.hpp"

namespace krys::web::css::computed
{
  struct MathMLInheritedData
  {
    computed::MathDepth MathDepth {InitialMathDepth()};
    computed::MathShift MathShift {InitialMathShift()};
    computed::MathStyle MathStyle {InitialMathStyle()};

    KRYS_NODISCARD bool operator==(const MathMLInheritedData &) const noexcept = default;
  };
}
