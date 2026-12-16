#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Inline/Computed/AlignmentBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/BaselineShift.hpp"
#include "Krystal.Web/CSS/Inline/Computed/DominantBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/InitialLetter.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxTrim.hpp"
#include "Krystal.Web/CSS/Inline/Computed/VerticalAlign.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Inline Layout's properties that aren't inherited.
  struct InlineNonInheritedData
  {
    computed::VerticalAlign VerticalAlign {InitialVerticalAlign()};
    computed::TextBoxTrim TextBoxTrim {InitialTextBoxTrim()};
    computed::InitialLetter InitialLetter {InitialInitialLetter()};
    computed::AlignmentBaseline AlignmentBaseline {InitialAlignmentBaseline()};
    computed::BaselineShift BaselineShift {InitialBaselineShift()};
    computed::DominantBaseline DominantBaseline {InitialDominantBaseline()};

    KRYS_NODISCARD bool operator==(const InlineNonInheritedData &) const noexcept = default;
  };
}
