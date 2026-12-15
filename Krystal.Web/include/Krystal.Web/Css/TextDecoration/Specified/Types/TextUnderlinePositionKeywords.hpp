#pragma once

#include "Krystal.Web/Css/TextDecoration/Specified/Types/TextUnderlinePositionSide.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/Types/TextUnderlinePositionVertical.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ under | from-font ] || [ left | right ]`.
  struct TextUnderlinePositionKeywords : AnyOf<TextUnderlinePositionVertical, TextUnderlinePositionSide>
  {
    using AnyOf::AnyOf;
  };
}
