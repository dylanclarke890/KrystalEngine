#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/TryTactic.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/DashedIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief An @position-try rule to try, its flips, or both.
  // <dashed-ident> || <try-tactic>
  struct TryRuleAndTactic : AnyOf<DashedIdentifier, TryTactic>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD constexpr const Markable<DashedIdentifier> &Rule() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Markable<TryTactic> &Tactic() const noexcept
    {
      return Get<1>();
    }
  };
}
