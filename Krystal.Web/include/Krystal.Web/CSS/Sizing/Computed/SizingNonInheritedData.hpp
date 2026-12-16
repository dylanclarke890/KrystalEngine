#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/AspectRatio.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/BoxSizing.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/ContainIntrinsicSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MaximumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MinimumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Box Sizing's properties, none of which are inherited.
  struct SizingNonInheritedData
  {
    computed::BoxSizing BoxSizing {InitialBoxSizing()};
    PreferredSize Width {InitialWidth()};
    MinimumSize MinWidth {InitialMinWidth()};
    MaximumSize MaxWidth {InitialMaxWidth()};
    PreferredSize Height {InitialHeight()};
    MinimumSize MinHeight {InitialMinHeight()};
    MaximumSize MaxHeight {InitialMaxHeight()};
    computed::AspectRatio AspectRatio {InitialAspectRatio()};
    ContainIntrinsicSize ContainIntrinsicWidth {InitialContainIntrinsicWidth()};
    ContainIntrinsicSize ContainIntrinsicHeight {InitialContainIntrinsicHeight()};

    KRYS_NODISCARD bool operator==(const SizingNonInheritedData &) const noexcept = default;
  };
}
