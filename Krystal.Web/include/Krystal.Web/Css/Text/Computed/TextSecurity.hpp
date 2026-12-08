#pragma once

#include "Krystal.Web/Css/Text/Generic/TextSecurity.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether text is drawn as discs, as in password fields.
  // <'-internal-text-security'> = none | disc
  using TextSecurity = css::TextSecurity;
}
