#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/TryTactic.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief An @position-try rule to try, its flips, or both.
  // <dashed-ident> || <try-tactic>
  struct TryRuleAndTactic : AnyOf<DashedIdentifier, TryTactic>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD constexpr const Maybe<DashedIdentifier> &Rule() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<TryTactic> &Tactic() const noexcept
    {
      return Get<1>();
    }
  };
}
