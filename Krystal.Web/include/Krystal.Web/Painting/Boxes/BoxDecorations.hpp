#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Rendering/RenderBoxModelObject.hpp"

namespace krys::web::painting
{
  /// @brief Paints the borders of @p rect in @p style as the render tree's border painter does, each side
  /// in its style, joined at the corners and following the border radii, with the left and right sides left
  /// out of an inline box fragment that doesn't start or end the box.
  void PaintFragmentBorders(GraphicsContext &context, const css::ComputedStyle &style, const LayoutRect &rect,
                            float deviceScaleFactor, RectEdges<bool> closedEdges = RectEdges<bool> {true},
                            BleedAvoidance bleed = BleedAvoidance::None) noexcept;

  void PaintBoxDecorations(GraphicsContext &context, const layout::BoxFragment &fragment,
                           const LayoutRect &borderBox, const FragmentPaintScope &scope,
                           float deviceScaleFactor) noexcept;

  /// @brief Whether @p fragment is an outermost `<svg>` painted with the block flow it's in that isolates
  /// what blends in it, so its background and borders are painted with its content, as one group.
  KRYS_NODISCARD bool PaintsDecorationsWithContent(const layout::BoxFragment &fragment,
                                                   const FragmentPaintScope &scope) noexcept;

  /// @brief Paints the background and borders of each in-flow block box under @p fragment, which is at
  /// @p offset, in tree order: those in @p layer, if there's one, an inline box on its lines painted as a
  /// layer.
  void PaintBlockDecorations(GraphicsContext &context, const layout::BoxFragment &fragment,
                             LayoutPoint offset, const FragmentPaintScope &scope, float deviceScaleFactor,
                             const layout::Box *layer = nullptr) noexcept;

  /// @brief The rules between the columns of the multi-column container @p fragment, whose content is at @p
  /// offset, as the render tree's column sets place them: down each gap between columns that hold content,
  /// as high as the columns. None if it has none to draw.
  /// @see https://drafts.csswg.org/css-multicol-1/#column-gaps-and-rules
  KRYS_NODISCARD List<LayoutRect> FragmentColumnRules(const layout::BoxFragment &fragment,
                                                      LayoutPoint offset) noexcept;
}
