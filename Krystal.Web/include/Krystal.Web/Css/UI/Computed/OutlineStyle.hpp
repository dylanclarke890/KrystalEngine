#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/Css/UI/Generic/OutlineStyle.hpp"

namespace krys::web::css::computed
{
  // <'outline-style'> = auto | <outline-line-style>
  // https://drafts.csswg.org/css-ui-4/#propdef-outline-style
  using OutlineStyle = css::OutlineStyle;
}

namespace krys::web::css
{
  /// @brief The border style an outline is drawn with: the same style, or none for `auto`, which draws a
  /// focus ring.
  KRYS_NODISCARD constexpr Maybe<computed::BorderStyle> ToBorderStyle(OutlineStyle style) noexcept
  {
    switch (style)
    {
      case OutlineStyle::Auto:   return null;
      case OutlineStyle::None:   return computed::BorderStyle::None;
      case OutlineStyle::Inset:  return computed::BorderStyle::Inset;
      case OutlineStyle::Groove: return computed::BorderStyle::Groove;
      case OutlineStyle::Outset: return computed::BorderStyle::Outset;
      case OutlineStyle::Ridge:  return computed::BorderStyle::Ridge;
      case OutlineStyle::Dotted: return computed::BorderStyle::Dotted;
      case OutlineStyle::Dashed: return computed::BorderStyle::Dashed;
      case OutlineStyle::Solid:  return computed::BorderStyle::Solid;
      case OutlineStyle::Double: return computed::BorderStyle::Double;
    }
    return null;
  }
}
