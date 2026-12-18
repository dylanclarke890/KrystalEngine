#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Inline/Computed/DominantBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxEdge.hpp"

namespace krys::web::css::computed
{
  struct InlineInheritedData
  {
    computed::DominantBaseline DominantBaseline {InitialDominantBaseline()};
    computed::LineHeight LineHeight {InitialLineHeight()};
    computed::LineFitEdge LineFitEdge {InitialLineFitEdge()};
    computed::TextBoxEdge TextBoxEdge {InitialTextBoxEdge()};

    KRYS_NODISCARD bool operator==(const InlineInheritedData &) const noexcept = default;
  };
}
