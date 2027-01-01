#include "Krystal.Web/Painting/Placement/SelectionBounds.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/SelectionPainting.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include <algorithm>

namespace krys::web::painting
{
  namespace
  {
    /// @brief @p rect, of something on @p line of @p container, as far across the line as its highlight.
    KRYS_NODISCARD RectF AcrossLine(const layout::BoxFragment &container, const layout::LineFragment &line,
                                    RectF rect) noexcept
    {
      auto [top, bottom] = FragmentLineHighlightExtent(container, line);
      if (container.GeneratingBox->Style().GetWritingMode().IsHorizontal())
      {
        return {rect.X(), top.ToFloat(), rect.Width(), (bottom - top).ToFloat()};
      }
      return {top.ToFloat(), rect.Y(), (bottom - top).ToFloat(), rect.Height()};
    }
  }

  RectF SelectionBoundsIn(const FragmentPlacement &placement, const Position &start, const Position &end,
                          bool isClipped) noexcept
  {
    const auto &tree = placement.Tree();
    auto states = CollectFragmentSelectionStates(tree, start, end);
    CollectFragmentSelectionGeometry(states, placement.Root(), {});
    auto scope = FragmentPaintScope {.Tree = &tree, .SelectionStates = &states};
    auto bounds = Maybe<RectF> {};
    auto add = [&](const PlacedFragment &placed, const RectF &rect)
    {
      auto inView = Maybe<RectF> {};
      if (isClipped)
      {
        inView = placement.ClippedRectOf(placed, rect, nullptr, [](const FragmentOverflowClip &clip)
                                         { return RectF(FragmentOverflowClipRect(clip)); });
      }
      else
      {
        inView = placement.ToView(placed, rect).BoundingBox();
      }
      if (inView && !inView->IsEmpty())
      {
        bounds = bounds ? UnionRect(*bounds, *inView) : *inView;
      }
    };
    const auto addSVGText = [&](const Text &text, const PlacedFragment &placed, uint64 from, uint64 to)
    {
      auto inView = RectF {};
      for (const auto &quad : placement.QuadsOfText(text, from, to))
      {
        inView.Unite(quad.BoundingBox());
      }
      if (isClipped)
      {
        const auto visible =
          placement.ClippedRectOf(placed, placed.Rect, nullptr, [](const FragmentOverflowClip &clip)
                                  { return RectF(FragmentOverflowClipRect(clip)); });
        inView = visible ? Intersection(inView, *visible) : RectF {};
      }
      if (!inView.IsEmpty())
      {
        bounds = bounds ? UnionRect(*bounds, inView) : inView;
      }
    };
    for (const auto &[box, state] : states.States)
    {
      if (state == FragmentSelectionState::None)
      {
        continue;
      }
      if (box->IsInlineTextBox())
      {
        const auto *text = DynamicDowncast<Text>(FragmentTextNode(tree, *box));
        if (!text)
        {
          continue;
        }
        auto isStart = state == FragmentSelectionState::Start || state == FragmentSelectionState::Both;
        auto isEnd = state == FragmentSelectionState::End || state == FragmentSelectionState::Both;
        for (const auto &run : placement.TextRunsOf(*text))
        {
          if (run.Placed && run.Placed->SVG)
          {
            const auto from = isStart ? std::max<uint64>(states.StartOffset, run.Start) : run.Start;
            const auto to = isEnd ? std::min<uint64>(states.EndOffset, run.End) : run.End;
            if (from < to)
            {
              addSVGText(*text, *run.Placed, from, to);
            }
            continue;
          }
          if (!run.Line || !run.Placed || !run.Placed->Item || run.Placed->Item->GeneratingBox.get() != box)
          {
            continue;
          }
          const auto &item = *run.Placed->Item;
          auto from = isStart ? std::max<uint64>(states.StartOffset, run.Start) : run.Start;
          auto to = isEnd ? std::min<uint64>(states.EndOffset, run.End) : run.End;
          if (from >= to)
          {
            continue;
          }
          auto location = PointF(item.TextLeft, item.TextTop);
          auto length = static_cast<uint32>(item.Run().Length());
          auto rect = FragmentTextPartRect(item, RectF(location, SizeF(item.Rect.Size())),
                                           FragmentTextOffset(tree, item, from, length, 0, length),
                                           FragmentTextOffset(tree, item, to, length, 0, length));
          rect = AcrossLine(*run.Container, *run.Line, rect);
          rect.MoveBy(run.Placed->Rect.Location() - ToSizeF(location));
          add(*run.Placed, rect);
        }
        continue;
      }
      for (const auto &placed : placement.FragmentsOf(*box))
      {
        if (!placed.IsBox())
        {
          continue;
        }
        if (box->IsReplacedBox())
        {
          add(placed, placed.Rect);
        }
        if (auto gaps = FragmentSelectionGapBounds(*placed.Fragment, scope))
        {
          gaps->MoveBy(placed.Rect.Location());
          add(placed, *gaps);
        }
      }
    }
    return bounds.value_or(RectF {});
  }
}
