#pragma once

#include "Krystal.Web/Css/AnchorPosition/Specified/Types/PositionAreaValue.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/TryRuleAndTactic.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `position-try-fallbacks`.
  /// @grammar [ <dashed-ident> || <try-tactic> ] | <position-area>, an entry of <'position-try-fallbacks'>
  /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try-fallbacks
  struct PositionTryFallback : OneOf<TryRuleAndTactic, PositionAreaValue>
  {
    using OneOf::OneOf;
  };
}
