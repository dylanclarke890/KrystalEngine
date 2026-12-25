#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Borders/Used/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"
#include "Krystal.Web/Rendering/Painting/BorderEdge.hpp"
#include "Krystal.Web/Rendering/Painting/BorderPainter.hpp"
#include "Krystal.Web/Rendering/Painting/StyledMarkedText.hpp"
#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"

namespace krys::web::painting
{
  /// @brief The sides of @p item, a piece of an inline box, that it has: all of them if it's in one piece
  /// or its decorations are cloned, or else its box's start side on its first piece and its end side on its
  /// last, in the box's writing mode, as the render tree's inline boxes have them.
  /// @see https://drafts.csswg.org/css-break-3/#break-decoration
  KRYS_NODISCARD RectEdges<bool> InlineFragmentClosedEdges(const layout::InlineFragment &item) noexcept;

  /// @brief The strip that the pieces of @p item's inline box, on the lines of @p fragment and of those its
  /// block container has in other columns, make end to end, as if it weren't broken, placed so that
  /// @p item's is @p itemRect.
  /// @see https://drafts.csswg.org/css-break-4/#break-decoration
  KRYS_NODISCARD LayoutRect FragmentInlineStrip(const layout::BoxFragment &fragment,
                                                const layout::InlineFragment &item,
                                                const LayoutRect &itemRect) noexcept;

  /// @brief Paints @p image (a border image or mask border) of @p item, a piece of a split inline box on
  /// @p fragment's lines at @p itemRect: one image over the strip its pieces make end to end, clipped to
  /// the piece, out to the image's outsets on its closed sides.
  template <typename TImage>
  void PaintInlineNinePieceStrip(GraphicsContext &context, const layout::BoxFragment &fragment,
                                 const layout::InlineFragment &item, const LayoutRect &itemRect,
                                 const TImage &image, float deviceScaleFactor, bool asBorder) noexcept
  {
    const auto &style = item.Style();
    auto outsets = css::used::ImageOutsets(style, image);
    auto closedEdges = InlineFragmentClosedEdges(item);
    for (auto side : AllBoxSides)
    {
      if (!closedEdges.At(side))
      {
        outsets.SetAt(side, 0_lu);
      }
    }
    auto clipRect = itemRect;
    Expand(clipRect, outsets);
    GraphicsContextStateSaver stateSaver(context);
    context.Clip(RectF(clipRect));
    auto strip = FragmentInlineStrip(fragment, item, itemRect);
    if (asBorder)
    {
      BorderPainter(context, deviceScaleFactor).PaintBorder(strip, style);
      return;
    }
    if constexpr (SameType<TImage, css::computed::MaskBorder>)
    {
      BorderPainter(context, deviceScaleFactor).PaintNinePieceImage(strip, style, image);
    }
  }

  /// @brief The size that percentages of the margins and padding of inline boxes on @p fragment's lines are
  /// of: that of its content along its lines.
  KRYS_NODISCARD LayoutUnit FragmentInlineSize(const layout::BoxFragment &fragment) noexcept;

  /// @brief The used padding of an inline box with @p style on @p fragment's lines.
  KRYS_NODISCARD RectEdges<LayoutUnit> InlineBoxPadding(const css::ComputedStyle &style,
                                                        const layout::BoxFragment &fragment) noexcept;

  /// @brief Paints the background of @p item, a fragment of an inline box on @p fragment's lines (which is
  /// at @p offset) whose rectangle there is @p itemRect. Its images run along the strip its fragments make
  /// end to end, unless it's in one piece or `box-decoration-break: clone` repeats them in each.
  /// @see https://drafts.csswg.org/css-break-4/#break-decoration
  void PaintInlineBoxBackground(GraphicsContext &context, const layout::BoxFragment &fragment,
                                LayoutPoint offset, const layout::InlineFragment &item,
                                const LayoutRect &itemRect, const FragmentPaintScope &scope,
                                float deviceScaleFactor, bool carriesShadow, bool isMask = false) noexcept;

  /// @brief Paints the inline content of @p fragment, which is at @p offset, and of each block box under
  /// it, in tree order: a replaced box's image, and on each line, its inline boxes' backgrounds and borders
  /// and its text, in order; or only what's in @p layer, an inline box on its lines painted as a layer.
  void PaintInlineContent(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope, float deviceScaleFactor,
                          const layout::Box *layer = nullptr) noexcept;

  /// @brief The part of @p rect, on @p line of @p fragment, within the line's content along the block axis.
  KRYS_NODISCARD LayoutRect FragmentLineContentPart(const layout::BoxFragment &fragment,
                                                    const layout::LineFragment &line,
                                                    const LayoutRect &rect) noexcept;
}
