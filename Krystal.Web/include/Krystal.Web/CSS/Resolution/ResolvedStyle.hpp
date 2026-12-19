#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/MatchResult.hpp"
#include "Krystal.Web/CSS/Resolution/StyleRelations.hpp"

namespace krys::web::css
{
  /// @brief An element's style, with the relations its selectors noted and the declarations it was built
  /// from.
  /// @note Styles straight from the cascade aren't adjusted yet (AdjustComputedStyle); the functions that
  /// return them say so.
  struct ResolvedStyle
  {
    UniquePtr<ComputedStyle> Style;
    /// @brief The relations to elements around it that matching noted, for invalidation.
    UniquePtr<StyleRelationList> Relations;
    /// @brief The declarations the style was built from; none for styles that elements build themselves.
    RefPtr<const css::MatchResult> MatchResult;
  };
}
