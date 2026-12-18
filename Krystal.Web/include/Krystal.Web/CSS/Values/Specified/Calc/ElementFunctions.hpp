#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css::specified::calc
{
  struct RandomCachingKey;

  // The maths functions whose value depends on the element the style is for. A style that uses the sibling
  // functions is marked as doing so, since its siblings can change it.

  /// @brief `sibling-count()`, or null if the style isn't for an element.
  /// @see https://drafts.csswg.org/css-values-5/#funcdef-sibling-count
  KRYS_NODISCARD Maybe<double> EvaluateSiblingCount(ComputationContext *context) noexcept;

  /// @brief `sibling-index()`, or null if the style isn't for an element.
  /// @see https://drafts.csswg.org/css-values-5/#funcdef-sibling-index
  KRYS_NODISCARD Maybe<double> EvaluateSiblingIndex(ComputationContext *context) noexcept;

  /// @brief The random number that `random()` scales, or null if it's the element's own and there's none.
  /// @param elementShared Whether elements share the number, rather than each having its own.
  /// @see https://drafts.csswg.org/css-values-5/#random-caching
  KRYS_NODISCARD Maybe<double> RandomBaseValue(const ComputationContext &context, const RandomCachingKey &key,
                                               Maybe<keywords::ElementShared> elementShared) noexcept;
}
