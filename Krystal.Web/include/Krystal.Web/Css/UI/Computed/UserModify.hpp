#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether the user can edit the content of an element.
  // <'-internal-user-modify'> = read-only | read-write | read-write-plaintext-only
  enum class UserModify : uint8
  {
    ReadOnly,
    ReadWrite,
    ReadWritePlaintextOnly,
  };

  consteval UserModify MaxEnumValue(UserModify) noexcept
  {
    return UserModify::ReadWritePlaintextOnly;
  }
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::UserModify
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(ReadOnly) CASE(ReadWrite) CASE(ReadWritePlaintextOnly)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
