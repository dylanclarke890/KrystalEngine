#pragma once

#include "Krystal.Web/Css/Backgrounds/Specified/Types/BorderAreaOrText.hpp"
#include "Krystal.Web/Css/Box/Specified/Types/VisualBox.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `background-clip`.
  /// @grammar <bg-clip> = <visual-box> | [ border-area || text ]
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-clip
  struct BackgroundClip : OneOf<VisualBox, BorderAreaOrText>
  {
    using OneOf::OneOf;
  };
}
