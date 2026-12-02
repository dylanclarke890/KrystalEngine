#pragma once

#include "Krystal.Colour/DestinationColourSpace.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Paint/FilterGraph.hpp"

namespace krys
{
  class Colour;
}

namespace krys::web
{
  class Filter;
  class FilterEffect;
  class FilterEffectApplier;
  class FilterImage;
  class ImageBuffer;

  /// @brief Krystal.Web's accelerated filter backend: applying a filter's effects appends nodes to a
  /// Krystal.Paint filter graph, each effect's result holding the index of the node that computes it. The
  /// graph's sources are image buffers (a filter's source, and the images `feImage` draws), which the
  /// renderer turns into the images it reads.
  class FilterGraphBuilder
  {
    KRYS_NON_COPY_MOVABLE(FilterGraphBuilder);

  private:
    FilterGraph _graph;
    /// @brief The image buffers of the graph's sources, in order.
    List<Ref<ImageBuffer>> _sourceImages;
    /// @brief The graph's sources, by the rendering resource identifier of the image buffer each holds.
    HashMap<uint64, uint32> _sources;

  public:
    FilterGraphBuilder() noexcept;

    ~FilterGraphBuilder() noexcept;

    /// @brief The applier of @p effect, which appends its nodes.
    KRYS_NODISCARD UniquePtr<FilterEffectApplier> CreateApplier(const FilterEffect &effect) noexcept;

    /// @brief Appends @p effect's nodes, computing @p result from @p inputs.
    /// @return Whether the effect can be computed so.
    KRYS_NODISCARD bool Apply(const FilterEffect &effect, const Filter &filter,
                              Span<const Ref<FilterImage>> inputs, FilterImage &result) noexcept;

    /// @brief Ends the graph with @p result, in sRGB.
    /// @return Whether there's a graph to render.
    KRYS_NODISCARD bool Finish(FilterImage &result) noexcept;

    KRYS_NODISCARD const FilterGraph &Graph() const noexcept KRYS_LIFETIME_BOUND
    {
      return _graph;
    }

    /// @brief The image buffers the graph's sources hold, in order.
    KRYS_NODISCARD Span<const Ref<ImageBuffer>> SourceImages() const noexcept KRYS_LIFETIME_BOUND
    {
      return _sourceImages;
    }

    /// @brief A source holding @p buffer over @p region, which the builder keeps alive.
    KRYS_NODISCARD FilterInput SourceFor(ImageBuffer &buffer, const RectI &region) noexcept;

    /// @brief Appends @p node, returning its index.
    uint32 AddNode(FilterNode node) noexcept;

    /// @brief A node over @p result's pixels, in its colour space.
    KRYS_NODISCARD static FilterNode NodeFor(FilterNode::Kind kind, const FilterImage &result) noexcept;

    /// @brief @p colour's straight components in @p colorSpace, from 0 to 1.
    KRYS_NODISCARD static Array<float, 4> ComponentsOf(const Colour &colour,
                                                       DestinationColourSpace colorSpace) noexcept;

    /// @brief @p rect with any negative size as 0, as a node's region.
    KRYS_NODISCARD static RectI Region(RectI rect) noexcept;

  private:
    /// @brief What reads @p image: the node computing it, or a source holding its image buffer.
    KRYS_NODISCARD Maybe<FilterInput> InputFor(FilterImage &image) noexcept;
  };
}
