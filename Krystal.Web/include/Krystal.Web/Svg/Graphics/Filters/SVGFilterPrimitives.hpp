#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web
{
  class GraphicsContext;
  class SVGElement;
  class SVGFilterElement;

  /// @brief @p filterElement's primitives and region for a target with @p referenceBox, @p contextElement
  /// resolving their lengths; none when the filter has no primitives or an invalid one.
  /// @param destinationContext What `feImage` draws an element it references for.
  KRYS_NODISCARD Maybe<FilterPrimitiveGraph>
    BuildFilterPrimitiveGraph(const SVGElement *contextElement, const SVGFilterElement &filterElement,
                              const RectF &referenceBox, const GraphicsContext &destinationContext) noexcept;

  /// @brief How far @p filterElement draws past a target with @p targetBoundingBox: each primitive's outsets
  /// added to the largest of its inputs'.
  KRYS_NODISCARD IntOutsets FilterOutsets(const SVGFilterElement &filterElement,
                                          const RectF &targetBoundingBox) noexcept;

  /// @brief Whether @p filterElement leaves what it filters as it is: it has primitives, and each its result
  /// reads is the identity.
  KRYS_NODISCARD bool IsIdentityFilter(const SVGFilterElement &filterElement) noexcept;

  /// @brief Writes @p graph for render tree dumps: from its result, each primitive before its inputs, those
  /// indented below it.
  void WriteFilterPrimitiveGraph(TextStream &ts, const FilterPrimitiveGraph &graph) noexcept;
}
