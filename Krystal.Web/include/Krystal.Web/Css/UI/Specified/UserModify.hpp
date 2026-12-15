#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief Whether the user can edit the content of an element.
  /// @grammar <'-internal-user-modify'> = read-only | read-write | read-write-plaintext-only
  struct UserModify : OneOf<keywords::ReadOnly, keywords::ReadWrite, keywords::ReadWritePlaintextOnly>
  {
    using OneOf::OneOf;
  };
}
