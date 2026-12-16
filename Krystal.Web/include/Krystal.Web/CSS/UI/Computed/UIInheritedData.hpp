#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/ColorOrAuto.hpp"
#include "Krystal.Web/CSS/UI/Computed/Cursor.hpp"
#include "Krystal.Web/CSS/UI/Computed/PointerEvents.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserModify.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserSelect.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline ColorOrAuto InitialAccentColor() noexcept
  {
    return keywords::Auto {};
  }

  KRYS_NODISCARD inline ColorOrAuto InitialCaretColor() noexcept
  {
    return keywords::Auto {};
  }

  /// @brief The computed values of CSS Basic User Interface's inherited properties.
  struct UIInheritedData
  {
    ColorOrAuto AccentColor {InitialAccentColor()};
    ColorOrAuto CaretColor {InitialCaretColor()};
    computed::Cursor Cursor {InitialCursor()};
    computed::PointerEvents PointerEvents {InitialPointerEvents()};
    computed::UserModify UserModify {InitialUserModify()};
    computed::UserSelect UserSelect {InitialUserSelect()};

    KRYS_NODISCARD bool operator==(const UIInheritedData &) const noexcept = default;
  };
}
