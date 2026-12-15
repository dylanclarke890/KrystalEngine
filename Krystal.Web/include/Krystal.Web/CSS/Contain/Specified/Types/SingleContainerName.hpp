#pragma once

#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::specified
{
  /// @brief A container's name, in `container-name` and in `@container`.
  /// @grammar <custom-ident>, excluding none, and, not and or
  /// @see https://drafts.csswg.org/css-conditional-5/#propdef-container-name
  using SingleContainerName =
    CustomIdentifierExcluding<keywords::None, keywords::And, keywords::Or, keywords::Not>;
}
