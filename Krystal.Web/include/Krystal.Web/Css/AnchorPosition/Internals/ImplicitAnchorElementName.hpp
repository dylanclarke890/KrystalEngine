#pragma once

#include "Krystal.Web/Css/Scoping/Computed/ScopedName.hpp"

namespace krys::web::css::detail
{
  /// @brief The name that stands for the implicit anchor element: `position-anchor: auto`'s default anchor
  /// name. Authors' names start with `--`, so it can't clash with one.
  KRYS_NODISCARD const computed::ScopedName &ImplicitAnchorElementName() noexcept;
}
