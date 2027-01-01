#pragma once

#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"

namespace krys::web::painting
{
  /// @brief Paints what's under @p fragment, which is at @p offset: the in-flow block boxes' backgrounds
  /// and borders, then the floats, then the inline content and the outlines; or only what's in @p layer, an
  /// inline box on its lines painted as a layer.
  /// @see https://www.w3.org/TR/CSS2/zindex.html#painting-order
  void PaintBlockContents(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope, float deviceScaleFactor,
                          const layout::Box *layer = nullptr) noexcept;

  /// @brief Paints @p fragment, whose border box is @p borderBox, on its own: its background and borders,
  /// its contents, and then its outline.
  void PaintWholeFragment(GraphicsContext &context, const layout::BoxFragment &fragment,
                          const LayoutRect &borderBox, const FragmentPaintScope &scope,
                          float deviceScaleFactor) noexcept;

  /// @brief Paints a layer's own flow under @p fragment, at @p offset (its block contents, clipped if it
  /// clips its overflow), then its outline at @p borderBox.
  void PaintLayerFlow(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                      const LayoutRect &borderBox, const FragmentPaintScope &scope,
                      float deviceScaleFactor) noexcept;
}
