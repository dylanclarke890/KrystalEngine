#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Document;
  class FrameView;
  class GraphicsContext;

  /// @brief A document's box tree, and the fragments it's laid out into.
  class FrameFragments
  {
    KRYS_NON_COPY_MOVABLE(FrameFragments);

  private:
    layout::BoxTree _tree;
    layout::BoxFragment _root;

  public:
    /// @brief Builds the boxes of @p document, whose styles must be up to date, and lays them out in a
    /// viewport of @p viewportSize.
    FrameFragments(Document &document, LayoutSize viewportSize) noexcept;

    ~FrameFragments() noexcept;

    /// @brief Paints what @p view shows of them: the document scrolled as far as the view is, over the view's
    /// base background, with its scrollbars.
    void Paint(GraphicsContext &context, const FrameView &view, float deviceScaleFactor = 1) const noexcept;
  };
}
