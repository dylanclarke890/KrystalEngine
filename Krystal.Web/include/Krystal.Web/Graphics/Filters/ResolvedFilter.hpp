#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Paint/FilterGraph.hpp"
#include "Krystal.Paint/LayerFilter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGeometry.hpp"
#include "Krystal.Web/Graphics/Filters/FilterStyle.hpp"

namespace krys::web
{
  class ImageBuffer;
  struct FilterChain;

  /// @brief A filter resolved for one source: the graph that renders it, and the images the graph reads.
  struct ResolvedFilter
  {
    krys::FilterGraph Graph;
    /// @brief The images of the graph's sources, in order: null for the filtered source.
    List<RefPtr<ImageBuffer>> SourceImages;
    /// @brief Where the graph's result goes, in the filter's scaled coordinates.
    RectI ResultRect;
    /// @brief The scale the graph renders at (the filter's coordinates to the graph's pixels).
    SizeF Scale;
  };

  /// @brief @p geometry with its scale lowered as far as its region, scaled, needs to fit in an image buffer.
  KRYS_NODISCARD FilterGeometry ClampedFilterGeometry(FilterGeometry geometry) noexcept;

  /// @brief A rectangle around all that's drawn, of the source too, for what shows of @p filter's result to
  /// be right: that (its geometry's `VisibleRect`) and as far around it as its primitives reach.
  KRYS_NODISCARD RectF DrawnRect(const FilterChain &filter) noexcept;

  /// @brief @p filter resolved for a source holding @p sourceImageRect (in the filter's coordinates); null
  /// when it draws nothing, or a primitive's result would be too big.
  KRYS_NODISCARD Maybe<ResolvedFilter> ResolveFilter(const FilterChain &filter,
                                                     const RectF &sourceImageRect) noexcept;

  /// @brief Whether @p filter can be applied by transparency layers with layer filters, as a graphics
  /// context does without rendering a graph: CSS functions a layer filter has, and no SVG filter.
  KRYS_NODISCARD bool CanApplyAsLayerFilters(const FilterChain &filter) noexcept;

  /// @brief The transparency layers that apply @p filter (which `CanApplyAsLayerFilters`) to a source holding
  /// @p sourceImageRect, the last function's first: each layer's filter and where its result goes.
  KRYS_NODISCARD FilterStyleVector ToLayerFilters(const FilterChain &filter,
                                                  const RectF &sourceImageRect) noexcept;

  /// @brief Where a layer with @p filter is drawn for all that shows in @p clip: in the clip, and as far
  /// outside as a blur or a shadow takes what's drawn there.
  KRYS_NODISCARD RectF LayerFilterSource(const LayerFilter &filter, const RectF &clip) noexcept;
}
