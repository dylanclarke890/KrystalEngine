#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"

namespace krys::web
{
  struct BlendingContext;

  /// @brief The filter primitive @p function is short for.
  /// @see https://drafts.csswg.org/filter-effects-1/#ShorthandEquivalents
  KRYS_NODISCARD FilterPrimitive::Effect ToFilterPrimitive(const krys::FilterFunction &function) noexcept;

  /// @brief How far past what's drawn @p function draws: a blur's or a shadow's reach.
  KRYS_NODISCARD IntOutsets Outsets(const krys::FilterFunction &function) noexcept;

  /// @brief How far past what's drawn @p functions draw, one after another.
  KRYS_NODISCARD IntOutsets Outsets(Span<const krys::FilterFunction> functions) noexcept;

  /// @brief Whether @p a and @p b are the same functions in the same order, whatever their values.
  KRYS_NODISCARD bool FunctionKindsMatch(Span<const krys::FilterFunction> a,
                                         Span<const krys::FilterFunction> b) noexcept;

  /// @brief @p from blended into @p to, either of which is the identity when null (not both); @p to when
  /// they're different functions. Amounts stay in their functions' ranges.
  /// @see https://drafts.csswg.org/filter-effects-1/#interpolation-of-filter-functions
  KRYS_NODISCARD krys::FilterFunction Blend(const krys::FilterFunction *from, const krys::FilterFunction *to,
                                            const BlendingContext &context) noexcept;
}
