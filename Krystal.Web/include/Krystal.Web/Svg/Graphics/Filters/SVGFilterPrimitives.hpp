#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"

namespace krys::web
{
  class GraphicsContext;
  class SVGElement;
  class SVGFilterElement;

  /// @brief @p filterElement's primitives and region for a target with @p referenceBox, @p contextElement
  /// resolving their lengths; none when the filter has no primitives, an invalid one, or an empty region.
  /// @param destinationContext What `feImage` draws an element it references for.
  KRYS_NODISCARD Maybe<FilterPrimitiveGraph>
    BuildFilterPrimitiveGraph(const SVGElement *contextElement, const SVGFilterElement &filterElement,
                              const RectF &referenceBox, const GraphicsContext &destinationContext) noexcept;
}
