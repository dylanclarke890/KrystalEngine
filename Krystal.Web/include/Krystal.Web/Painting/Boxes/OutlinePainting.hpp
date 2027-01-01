#pragma once

#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"

namespace krys::web::painting
{
  /// @brief Paints the outline of @p fragment, whose border box is @p borderBox, if it's visible and has
  /// one: a focus ring around it and its content for `outline-style: auto`. An image also paints the focus
  /// ring of an area of its map.
  /// @see https://drafts.csswg.org/css-ui-4/#outline-props
  void PaintBoxOutline(GraphicsContext &context, const layout::BoxFragment &fragment,
                       const LayoutRect &borderBox, const FragmentPaintScope &scope,
                       float deviceScaleFactor) noexcept;

  /// @brief Paints the outlines under @p fragment, which is at @p offset, that its flow paints: its inline
  /// boxes', then each in-flow block's under it, its descendants' first; floats, atomic inline-level boxes
  /// and layers paint their own, @p layer, an inline box on its lines, among them.
  void PaintFlowOutlines(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                         const FragmentPaintScope &scope, float deviceScaleFactor,
                         const layout::Box *layer = nullptr) noexcept;
}
