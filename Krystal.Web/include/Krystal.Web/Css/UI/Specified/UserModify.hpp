#pragma once

#include "Krystal.Web/Css/UI/Generic/UserModify.hpp"

namespace krys::web::css::specified
{
  /// @brief Whether the user can edit the content of an element.
  // <'-internal-user-modify'> = read-only | read-write | read-write-plaintext-only
  using UserModify = css::UserModify;
}
