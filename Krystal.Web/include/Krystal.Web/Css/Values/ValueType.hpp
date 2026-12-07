#pragma once

#include "Krystal.Core/Enum.hpp"

namespace krys::web::css
{
  /// @brief The class of a `Value`, which its operations switch on to reach the class's own version.
  enum class ValueType : uint8
  {
    CustomProperty,
    FontFaceSrcLocal,
    FontFaceSrcResource,
    FontStyleRange,
    Function,
    PendingSubstitution,
    Primitive,
    Typed,
    UnicodeRange,
    ValueList,
    VariableReference,
  };

  consteval ValueType MaxEnumValue(ValueType) noexcept
  {
    return ValueType::VariableReference;
  }
}
