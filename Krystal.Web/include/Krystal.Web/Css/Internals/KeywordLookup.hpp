#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css
{
  /// @brief Looks up a property by name, ignoring ASCII case.
  /// @return The property, or PropertyId::Invalid if the name is empty, too long, contains non-ASCII
  /// characters or isn't a known property.
  KRYS_NODISCARD css::PropertyId PropertyIdFromName(CSSOMStringView name) noexcept;

  /// @brief Looks up a value keyword by name, ignoring ASCII case.
  /// @return The keyword, or ValueId::Invalid if the name is empty, too long, contains non-ASCII characters
  /// or isn't a known keyword.
  KRYS_NODISCARD css::ValueId ValueIdFromName(CSSOMStringView name) noexcept;

  /// @brief Whether `propertyName` is a custom property name (`--` followed by at least one character).
  KRYS_NODISCARD bool IsCustomPropertyName(CSSOMStringView propertyName) noexcept;
}
