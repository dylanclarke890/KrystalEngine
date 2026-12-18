#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  enum class PropertyId : uint16;
}

namespace krys::web::css::used
{
  /// @brief Whether the page setting @p property on @p element replaces the appearance the theme gives it:
  /// a background or a border on a control that the user agent styles as a widget.
  /// @see https://drafts.csswg.org/css-ui-4/#appearance-disabling-properties
  KRYS_NODISCARD bool ReplacesNativeAppearance(PropertyId property, const Element &element) noexcept;
}
