#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/CSS/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnCount.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnFill.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnSpan.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnWidth.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline Color InitialColumnRuleColor() noexcept
  {
    return keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr BorderStyle InitialColumnRuleStyle() noexcept
  {
    return BorderStyle::None;
  }

  KRYS_NODISCARD constexpr LineWidth InitialColumnRuleWidth() noexcept
  {
    return keywords::Medium {};
  }

  /// @brief The computed values of CSS Multi-column Layout's properties, none of which are inherited.
  struct MulticolNonInheritedData
  {
    computed::ColumnCount ColumnCount {InitialColumnCount()};
    computed::ColumnFill ColumnFill {InitialColumnFill()};
    computed::ColumnSpan ColumnSpan {InitialColumnSpan()};
    computed::ColumnWidth ColumnWidth {InitialColumnWidth()};
    Color ColumnRuleColor {InitialColumnRuleColor()};
    BorderStyle ColumnRuleStyle {InitialColumnRuleStyle()};
    LineWidth ColumnRuleWidth {InitialColumnRuleWidth()};

    KRYS_NODISCARD bool operator==(const MulticolNonInheritedData &) const noexcept = default;
  };
}
