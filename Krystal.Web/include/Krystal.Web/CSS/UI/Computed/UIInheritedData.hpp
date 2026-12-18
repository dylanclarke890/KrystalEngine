#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/UI/Computed/AccentColor.hpp"
#include "Krystal.Web/CSS/UI/Computed/CaretColor.hpp"
#include "Krystal.Web/CSS/UI/Computed/Cursor.hpp"
#include "Krystal.Web/CSS/UI/Computed/PointerEvents.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserModify.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserSelect.hpp"

namespace krys::web::css::computed
{
  struct UIInheritedData
  {
    computed::AccentColor AccentColor {InitialAccentColor()};
    computed::CaretColor CaretColor {InitialCaretColor()};
    computed::Cursor Cursor {InitialCursor()};
    computed::PointerEvents PointerEvents {InitialPointerEvents()};
    computed::UserModify UserModify {InitialUserModify()};
    computed::UserSelect UserSelect {InitialUserSelect()};

    KRYS_NODISCARD bool operator==(const UIInheritedData &) const noexcept = default;
  };
}
