#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"

namespace krys::web::painting
{
  /// @brief Paints @p fragment's scrollbars, the corner between them and its resizer, at @p borderBox, as
  /// the render tree's scrollable areas paint them: along the inside of its borders, in the room layout
  /// left them, with thumbs as long as the share of its scrollable overflow its client box shows, and as
  /// far along as its content is scrolled from its start.
  /// @see https://drafts.csswg.org/css-overflow-3/#scrollbar-layout
  void PaintFragmentScrollbars(GraphicsContext &context, const layout::BoxFragment &fragment,
                               const LayoutRect &borderBox, const FragmentPaintScope &scope,
                               bool overlayPass = false) noexcept;

  /// @brief Paints the overlay scrollbars under @p fragment, which is at @p offset, over everything else,
  /// as the render tree paints them in a pass of their own: each scroll container's within the clips of the
  /// boxes clipping it (@p clips and those under them), where they're scrolled to.
  void PaintOverlayScrollbars(GraphicsContext &context, const layout::BoxFragment &fragment,
                              LayoutPoint offset, const FragmentPaintScope &scope,
                              const List<FragmentOverflowClip> &clips, float deviceScaleFactor) noexcept;

  /// @brief The view @p root, the initial containing block's fragment, is laid out in: it, and the
  /// viewport's scrollbars beside it.
  KRYS_NODISCARD LayoutRect ViewRect(const layout::BoxFragment &root) noexcept;

  /// @brief Paints the viewport's scrollbars, over everything else, as the render tree's frame view paints
  /// them: along the bottom and the end of the view, with the corner between them, styled by the root
  /// element, with thumbs for how much of the document shows and how far it's scrolled.
  void PaintViewportScrollbars(GraphicsContext &context, const layout::BoxFragment &root,
                               const FragmentPaintScope &scope, const AffineTransform &toView) noexcept;
}
