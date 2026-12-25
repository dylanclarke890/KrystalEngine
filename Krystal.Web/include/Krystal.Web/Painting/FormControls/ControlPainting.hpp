#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/FormControls/ListBoxPainter.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Rendering/Painting/BorderEdge.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/Painting/StyledMarkedText.hpp"
#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"

namespace krys::web::painting
{
  /// @brief Calls @p function with a painter of the rows of @p fragment, at @p offset, and its padding box,
  /// if it's a list box.
  template <typename TFunc>
  void WithListBoxPainter(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope, TFunc &&function) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    const auto *select = layout::ListBoxOf(scope.Tree->GeneratingElement(box));
    if (!select)
    {
      return;
    }
    auto border = FragmentBorderWidths(box.Style());
    auto paddingBox = LayoutRect(offset, fragment.BorderBoxRect.Size());
    paddingBox.Contract({border.Left() + border.Right(), border.Top() + border.Bottom()});
    paddingBox.Move(border.Left(), border.Top());
    auto contentBox = fragment.ContentBoxRect;
    contentBox.MoveBy(offset);
    function(ListBoxPainter(context, *select, box.Style(), contentBox, paddingBox,
                            FragmentScrollOffset(box, scope).Height()),
             paddingBox);
  }

  /// @brief Clips @p context to @p paddingBox, that of a control with @p style at @p borderBox.
  void ClipToControlPaddingBox(GraphicsContext &context, const css::ComputedStyle &style,
                               const LayoutRect &borderBox, const LayoutRect &paddingBox,
                               float deviceScaleFactor) noexcept;

  /// @brief The rect of the track of the slider @p fragment, whose border box is at @p borderBox, shows,
  /// relative to it; empty if it shows none.
  KRYS_NODISCARD RectI SliderTrackRect(const layout::BoxFragment &fragment, const LayoutRect &borderBox,
                                       const FragmentPaintScope &scope) noexcept;

  /// @brief Paints the text after the button of @p fragment, at @p offset, if it's a file input: on the
  /// baseline of the button's text, clipped to its padding box.
  void PaintFileInputText(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope) noexcept;
}
