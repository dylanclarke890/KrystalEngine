#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Gfx/CommandBuffer.hpp"
#include "Krystal.Gfx/Handles.hpp"
#include "Krystal.Paint/FilterGraph.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffectApplier.hpp"

namespace krys::web
{
  class FilterEffect;
  class ImageBuffer;
}

namespace krys::boo
{
  class ImageBufferTextures;

  /// @brief Krystal.Web's accelerated filter backend: applying a filter's effects appends nodes to a Render2D
  /// filter graph, each effect's result holding the index of the node that computes it.
  /// @note Image buffers the graph reads (a filter's source, and the images `feImage` draws) are rendered
  /// into textures as they're read.
  class FilterGraph2DBuilder
  {
    KRYS_NON_COPY_MOVABLE(FilterGraph2DBuilder);

  private:
    ImageBufferTextures &_imageBuffers;
    gfx::CommandBuffer &_commands;
    FilterGraph _graph;
    /// @brief The textures of the graph's sources, in order.
    List<gfx::TextureHandle> _sourceTextures;
    /// @brief The graph's sources, by the rendering resource identifier of the image buffer each holds.
    HashMap<uint64, uint32> _sources;
    /// @brief The image buffers `feImage` effects drew into, kept until the graph is rendered.
    List<Ref<web::ImageBuffer>> _images;

  public:
    FilterGraph2DBuilder(ImageBufferTextures &imageBuffers, gfx::CommandBuffer &commands) noexcept;

    ~FilterGraph2DBuilder() noexcept;

    /// @brief The applier of @p effect, which appends its nodes; null for an effect it can't apply.
    KRYS_NODISCARD UniquePtr<web::FilterEffectApplier>
      CreateApplier(const web::FilterEffect &effect) noexcept;

    /// @brief Ends the graph with @p result, in sRGB.
    /// @return Whether there's a graph to render.
    KRYS_NODISCARD bool Finish(web::FilterImage &result) noexcept;

    KRYS_NODISCARD const FilterGraph &Graph() const noexcept
    {
      return _graph;
    }

    /// @brief The textures the graph's sources read, in order.
    KRYS_NODISCARD Span<const gfx::TextureHandle> SourceTextures() const noexcept
    {
      return _sourceTextures;
    }

    /// @brief Appends @p effect's nodes, computing @p result from @p inputs.
    /// @return Whether it could.
    KRYS_NODISCARD bool Apply(const web::FilterEffect &effect, const web::Filter &filter,
                              Span<const Ref<web::FilterImage>> inputs, web::FilterImage &result) noexcept;

  private:
    /// @brief What reads @p image: the node computing it, or a source holding its image buffer.
    KRYS_NODISCARD Maybe<FilterInput> InputFor(web::FilterImage &image) noexcept;

    /// @brief A source holding @p buffer over @p region.
    KRYS_NODISCARD Maybe<FilterInput> SourceFor(web::ImageBuffer &buffer, const RectI &region) noexcept;

    /// @brief Appends @p node, returning its index.
    uint32 AddNode(FilterNode &&node) noexcept;
  };
}
