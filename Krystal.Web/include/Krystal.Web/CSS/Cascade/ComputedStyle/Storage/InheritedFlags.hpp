#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Display/Computed/Visibility.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/UI/Computed/CursorType.hpp"

namespace krys::web::css::computed
{
  struct InheritedFlags
  {
    uint8 Visibility : EnumBitWidth<css::computed::Visibility>;
    bool HasExplicitlySetColor : 1;

    InheritedFlags() noexcept;

    KRYS_NODISCARD bool operator==(const InheritedFlags &) const noexcept = default;
  };
}
