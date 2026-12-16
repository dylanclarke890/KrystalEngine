#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/UI/Computed/Appearance.hpp"
#include "Krystal.Web/CSS/UI/Computed/OutlineStyle.hpp"
#include "Krystal.Web/CSS/UI/Computed/Resize.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserDrag.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline Color InitialOutlineColor() noexcept
  {
    return keywords::Currentcolor {};
  }

  KRYS_NODISCARD constexpr Length<> InitialOutlineOffset() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD constexpr LineWidth InitialOutlineWidth() noexcept
  {
    return keywords::Medium {};
  }

  /// @brief The computed values of CSS Basic User Interface's properties that aren't inherited.
  struct UINonInheritedData
  {
    computed::Appearance Appearance {InitialAppearance()};
    Color OutlineColor {InitialOutlineColor()};
    Length<> OutlineOffset {InitialOutlineOffset()};
    computed::OutlineStyle OutlineStyle {InitialOutlineStyle()};
    LineWidth OutlineWidth {InitialOutlineWidth()};
    computed::Resize Resize {InitialResize()};
    computed::UserDrag UserDrag {InitialUserDrag()};

    KRYS_NODISCARD bool operator==(const UINonInheritedData &) const noexcept = default;
  };
}
