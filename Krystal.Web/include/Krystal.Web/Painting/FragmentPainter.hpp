#pragma once

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::layout
{
  struct BoxFragment;
}

namespace krys::web::painting
{
  /// @brief Paints a fragment tree, from the initial containing block's fragment @p root, into @p context,
  /// snapping backgrounds and borders to the pixels of a device with @p deviceScaleFactor.
  /// @note In the order CSS 2's Appendix E gives for content with no positioned or stacking-context
  /// descendants: the canvas background (the root element's, or the body's), then each in-flow block box's
  /// background and borders in tree order, then each float as a whole, then each line's inline boxes'
  /// backgrounds and borders and its text. Backgrounds are only `background-color`, over the border box;
  /// borders only `solid`, with square corners; text has no decorations, shadows or emphasis marks.
  /// @see https://www.w3.org/TR/CSS2/zindex.html
  void PaintFragmentTree(const layout::BoxFragment &root, GraphicsContext &context,
                         float deviceScaleFactor = 1) noexcept;
}
