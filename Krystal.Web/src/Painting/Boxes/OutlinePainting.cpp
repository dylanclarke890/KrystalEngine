#include "Krystal.Web/Painting/Boxes/OutlinePainting.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Floats/BoxLayoutShape.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Boxes/OutlinePainter.hpp"
#include "Krystal.Web/Painting/FormControls/ControlPainting.hpp"
#include "Krystal.Web/Painting/FormControls/ListBoxPainter.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/Text/LinePainting.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::painting
{
  namespace
  {
    /// @brief Collects the rectangles a focus ring goes around for @p fragment at @p offset: its border box,
    /// its lines' root inline boxes and its children's, unless it clips its overflow; or a row of a
    /// list box.
    void CollectFragmentFocusRingRects(GraphicsContext &context, const layout::BoxFragment &fragment,
                                       LayoutPoint offset, const FragmentPaintScope &scope,
                                       List<LayoutRect> &rects) noexcept
    {
      auto focusedRow = Maybe<LayoutRect> {};
      WithListBoxPainter(context, fragment, offset, scope,
                         [&](const ListBoxPainter &painter, const LayoutRect &)
                         { focusedRow = painter.FocusedRow(); });
      if (focusedRow)
      {
        rects.push_back(*focusedRow);
        return;
      }
      if (!fragment.BorderBoxRect.IsEmpty())
      {
        rects.emplace_back(offset, fragment.BorderBoxRect.Size());
      }
      if (!fragment.GeneratingBox->IsOverflowVisible())
      {
        return;
      }
      for (const auto &line : fragment.Lines)
      {
        if (line.HeldBlock)
        {
          continue;
        }
        auto rect = FragmentLineContentPart(fragment, line, line.RootInlineBoxRect);
        rect.MoveBy(offset);
        if (!rect.IsEmpty())
        {
          rects.push_back(rect);
        }
      }
      for (const auto &child : fragment.Children)
      {
        if (child.GeneratingBox->IsListMarkerBox() || child.GeneratingBox->IsOutOfFlowPositioned())
        {
          continue;
        }
        auto childOffset = offset;
        childOffset.MoveBy(child.BorderBoxRect.Location());
        CollectFragmentFocusRingRects(context, child, childOffset, scope, rects);
      }
    }
  }

  void PaintBoxOutline(GraphicsContext &context, const layout::BoxFragment &fragment,
                       const LayoutRect &borderBox, const FragmentPaintScope &scope,
                       float deviceScaleFactor) noexcept
  {
    const auto &style = fragment.GeneratingBox->Style();
    if (!css::computed::HasOutline(style) || !IsFragmentVisible(style))
    {
      return;
    }
    // A theme that draws a control's focus ring draws it with the control.
    if (style.OutlineStyle() == css::computed::OutlineStyle::Auto
        && !RenderTheme::Singleton().SupportsFocusRing(style))
    {
      List<LayoutRect> rects;
      CollectFragmentFocusRingRects(context, fragment, borderBox.Location(), scope, rects);
      OutlinePainter::PaintFocusRing(context, deviceScaleFactor, style, rects);
      return;
    }
    OutlinePainter::PaintOutline(context, deviceScaleFactor, style, borderBox);
  }

  namespace
  {
    /// @brief Paints the outlines of the inline boxes on @p fragment's lines (it being at @p offset), around
    /// their pieces where their content is, or only those in @p layer if there's one: those in an inline box
    /// painted as a layer are its to paint. A line of its own for a block breaks an outline in two. An
    /// outline is in its box's style on the line of its first piece.
    void PaintInlineOutlines(GraphicsContext &context, const layout::BoxFragment &fragment,
                             LayoutPoint offset, float deviceScaleFactor,
                             const layout::Box *layer = nullptr) noexcept
    {
      List<Pair<const layout::Box *, const css::ComputedStyle *>> boxes;
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          const auto &box = *item.GeneratingBox;
          const auto &style = item.Style();
          if (box.IsInlineBox() && !Is<layout::InlineTextBox>(box) && css::computed::HasOutline(style)
              && IsFragmentVisible(style) && (!layer || IsInInlineBox(box, *layer))
              && !OutermostLayerInlineBox(box, *fragment.GeneratingBox, layer)
              && std::ranges::none_of(boxes, [&](const auto &outlined) { return outlined.first == &box; }))
          {
            boxes.emplace_back(&box, &style);
          }
        }
      }
      for (const auto &[box, boxStyle] : boxes)
      {
        const auto &style = *boxStyle;
        List<LayoutRect> rects;
        if (style.OutlineStyle() == css::computed::OutlineStyle::Auto)
        {
          // Around its pieces and everything in it.
          for (const auto &line : fragment.Lines)
          {
            for (const auto &item : line.Items)
            {
              if (IsInInlineBox(*item.GeneratingBox, *box) && !item.Rect.IsEmpty())
              {
                auto rect = item.Rect;
                rect.MoveBy(offset);
                rects.push_back(rect);
              }
            }
          }
          OutlinePainter::PaintFocusRing(context, deviceScaleFactor, style, rects);
          continue;
        }
        auto paint = [&]
        {
          if (!rects.empty())
          {
            OutlinePainter::PaintOutlineWithLineRects(context, deviceScaleFactor, style, rects);
            rects.clear();
          }
        };
        for (const auto &line : fragment.Lines)
        {
          if (line.HeldBlock || line.IsFirstAfterColumnBreak)
          {
            paint();
          }
          for (const auto &item : line.Items)
          {
            if (line.HeldBlock || item.GeneratingBox.get() != box)
            {
              continue;
            }
            auto rect = FragmentLineContentPart(fragment, line, item.Rect);
            rect.MoveBy(offset);
            rects.push_back(rect);
          }
        }
        paint();
      }
    }
  }

  void PaintFlowOutlines(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                         const FragmentPaintScope &scope, float deviceScaleFactor,
                         const layout::Box *layer) noexcept
  {
    GraphicsContextStateSaver clipSaver(context, false);
    if (!layer)
    {
      EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
    }
    PaintInlineOutlines(context, fragment, offset, deviceScaleFactor, layer);
    auto visible = LayoutRect(context.ClipBounds());
    visible.Inflate(scope.HighlightReach);
    for (const auto &child : layer ? Span<const layout::BoxFragment>(fragment.Children)
                                   : ChildrenPaintedIn(fragment, offset, visible, scope))
    {
      if (IsPaintedSeparately(child) || SkipsFlowChild(fragment, child, layer))
      {
        continue;
      }
      auto borderBox = child.BorderBoxRect;
      borderBox.MoveBy(offset);
      if (IsPaintedOutside(child, borderBox.Location(), visible))
      {
        continue;
      }
      if (!ScrollsOnLayer(context, child, scope))
      {
        PaintFlowOutlines(context, child, borderBox.Location(), scope, deviceScaleFactor);
      }
      PaintBoxOutline(context, child, borderBox, scope, deviceScaleFactor);
    }
  }
}
