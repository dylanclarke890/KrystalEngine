#include "Krystal.Web/Editing/Selection/PositionAtPoint.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/EditingBehavior.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/RenderedLine.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestSource.hpp"
#include "Krystal.Web/Rendering/RenderObject.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief Finds the position closest to a point in fragments of the box layout.
    class PositionFinder
    {
    private:
      const painting::FragmentPlacement &_placement;

    public:
      explicit PositionFinder(const painting::FragmentPlacement &placement) noexcept : _placement(placement)
      {
      }

      /// @brief The position in @p fragment closest to @p point, from its border box's top left.
      KRYS_NODISCARD VisiblePosition InBox(const layout::BoxFragment &fragment,
                                           LayoutPoint point) const noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        auto *node = NodeOf(box);
        const auto &size = fragment.BorderBoxRect.Size();
        auto isHorizontal = box.Style().GetWritingMode().IsHorizontal();
        auto along = isHorizontal ? point.X() : point.Y();
        auto length = isHorizontal ? size.Width() : size.Height();
        if (box.IsReplacedBox())
        {
          return node ? At(*node, along <= length / 2 ? 0 : 1) : VisiblePosition {};
        }
        auto isTable = box.Style().Display() == css::computed::Display::Table || box.IsInlineTableBox();
        if (isTable && node && !LayoutRect(LayoutPoint {}, size).Contains(point))
        {
          return VisiblePosition(PreferringEditable(along <= length / 2 ? FirstPositionInOrBeforeNode(node)
                                                                        : LastPositionInOrAfterNode(node)));
        }
        if (!isTable && box.IsAtomicInlineBox() && node)
        {
          auto across = isHorizontal ? point.Y() : point.X();
          if (across < 0_lu)
          {
            return At(*node, 0);
          }
          if (along >= length || across >= (isHorizontal ? size.Height() : size.Width()))
          {
            return At(*node,
                      std::max<uint32>(1, static_cast<uint32>(dom::TreeQueries::CountChildNodes(*node))));
          }
        }
        point.Move(_placement.ScrollOffsetOf(box));
        if (!fragment.Lines.empty())
        {
          return OnLines(fragment, point);
        }
        auto isStack =
          box.IsBlockContainer() && !box.IsFlexBox() && !box.IsGridFormattingContext() && !isTable;
        if (isStack && fragment.RareData().ColumnSets.empty())
        {
          if (const auto *child = ChildAcross(fragment, point))
          {
            return InChild(fragment, *child, point);
          }
        }
        else if (const auto *child = ClosestChild(fragment, point))
        {
          return InBox(*child, point - ToLayoutSize(child->BorderBoxRect.Location()));
        }
        if (!node)
        {
          return {};
        }
        return isStack ? At(*node, 0)
                       : VisiblePosition(PreferringEditable(FirstPositionInOrBeforeNode(node)));
      }

      /// @brief The position in @p child of @p parent closest to @p point, from @p parent 's border box's top
      /// left, or beside @p child if only one of the two is editable.
      KRYS_NODISCARD VisiblePosition InChild(const layout::BoxFragment &parent,
                                             const layout::BoxFragment &child,
                                             LayoutPoint point) const noexcept
      {
        auto pointInChild = point - ToLayoutSize(child.BorderBoxRect.Location());
        auto *node = NodeOf(*child.GeneratingBox);
        auto *ancestor = NearestNodeOf(*parent.GeneratingBox);
        if (!node || !ancestor || !ancestor->ParentElement()
            || ancestor->HasEditableStyle() == node->HasEditableStyle())
        {
          return InBox(child, pointInChild);
        }
        auto isHorizontal = parent.GeneratingBox->Style().GetWritingMode().IsHorizontal();
        auto isBefore = isHorizontal ? pointInChild.X() < child.BorderBoxRect.Width() / 2
                                     : pointInChild.Y() < child.BorderBoxRect.Height() / 2;
        return At(*ancestor, static_cast<uint32>(dom::TreeQueries::Index(*node)) + (isBefore ? 0u : 1u));
      }

      /// @brief The position on @p fragment 's lines closest to @p point.
      KRYS_NODISCARD VisiblePosition OnLines(const layout::BoxFragment &fragment,
                                             LayoutPoint point) const noexcept
      {
        auto writingMode = fragment.GeneratingBox->Style().GetWritingMode();
        auto isHorizontal = writingMode.IsHorizontal();
        auto isFlipped = writingMode.IsBlockFlipped() && !isHorizontal;
        auto width = fragment.BorderBoxRect.Width();
        auto across = isHorizontal ? point.Y() : isFlipped ? width - point.X() : point.X();
        auto along = (isHorizontal ? point.X() : point.Y()).ToFloat();
        // From the lines' block-start side.
        auto extentOf = [&](const layout::LineFragment &line)
        {
          auto [top, bottom] = painting::FragmentLineHighlightExtent(fragment, line);
          return isFlipped ? Pair<LayoutUnit, LayoutUnit> {width - bottom, width - top}
                           : Pair<LayoutUnit, LayoutUnit> {top, bottom};
        };
        // In columns, only the lines of the one it's closest to.
        auto columnOf = [&](const layout::LineFragment &line)
        {
          return isHorizontal ? line.LineBoxRect.X() : line.LineBoxRect.Y();
        };
        auto column = Maybe<LayoutUnit> {};
        if (fragment.RareData().ColumnWidth > 0_lu)
        {
          for (const auto &line : fragment.Lines)
          {
            auto distance = [&](LayoutUnit left)
            {
              return std::max(
                {left - LayoutUnit(along), LayoutUnit(along) - left - fragment.RareData().ColumnWidth, 0_lu});
            };
            if (!column || distance(columnOf(line)) < distance(*column))
            {
              column = columnOf(line);
            }
          }
        }
        RefPtr<const RenderedLine> first;
        RefPtr<const RenderedLine> last;
        auto hit = false;
        for (size_t index = 0; index < fragment.Lines.size() && !hit; ++index)
        {
          const auto &line = fragment.Lines[index];
          if (column && columnOf(line) != *column)
          {
            continue;
          }
          auto rendered = AdoptRef(*new RenderedLine(_placement, fragment, index));
          if (!rendered->Leftmost())
          {
            continue;
          }
          if (!first)
          {
            first = rendered;
          }
          last = rendered;
          auto bottom = extentOf(line).second;
          hit = across < bottom || (isFlipped && across == bottom);
        }
        auto *node = NearestNodeOf(*fragment.GeneratingBox);
        if (!last)
        {
          return node ? At(*node, 0) : VisiblePosition {};
        }
        auto movesToEnds = EditingBehavior(_placement.Tree().GetDocument().GetSettings().EditingBehaviorType)
                             .ShouldMoveCaretToHorizontalBoundaryWhenPastTopOrBottom();
        if (movesToEnds)
        {
          auto isAbove = first == last
                         && across < std::min(extentOf(fragment.Lines[first->Index()]).first,
                                              isHorizontal ? fragment.ContentBoxRect.Y()
                                              : isFlipped  ? width - fragment.ContentBoxRect.MaxX()
                                                           : fragment.ContentBoxRect.X());
          auto leaf = isAbove ? first->FirstWithNode() : !hit ? last->LastWithNode() : RenderedLeaf {};
          if (leaf)
          {
            return At(*leaf.GetNode(), isAbove ? leaf.Start() : leaf.End());
          }
        }
        auto top = fragment.Lines[last->Index()].ContentTop;
        if (const auto *block = fragment.Lines[last->Index()].HeldBlock.get())
        {
          return PositionInChildAt(_placement, fragment, *block, point);
        }
        auto position = last->PositionInContainerAt(along, isHorizontal ? LayoutPoint(point.X(), top)
                                                                        : LayoutPoint(top, point.Y()));
        return position.IsNull() && node ? At(*node, 0) : position;
      }

    private:
      KRYS_NODISCARD Node *NodeOf(const layout::Box &box) const noexcept
      {
        auto *node = _placement.Tree().GeneratingNode(box);
        return Is<PseudoElement>(node) ? nullptr : node;
      }

      /// @brief The node of @p box or of the closest box it's in that has one.
      KRYS_NODISCARD Node *NearestNodeOf(const layout::Box &box) const noexcept
      {
        const auto *ancestor = &box;
        while (!NodeOf(*ancestor) && !Is<layout::InitialContainingBlock>(*ancestor))
        {
          ancestor = &ancestor->Parent();
        }
        return NodeOf(*ancestor);
      }

      KRYS_NODISCARD static VisiblePosition At(Node &node, uint32 offset) noexcept
      {
        return VisiblePosition(
          PreferringEditable(CreateDeprecatedLegacyPosition(ShareRefPtr(&node), offset)));
      }

      KRYS_NODISCARD static bool IsVisible(const layout::BoxFragment &fragment) noexcept
      {
        return fragment.GeneratingBox->Style().Visibility() == css::computed::Visibility::Visible;
      }

      /// @brief The child of @p fragment, whose children are one after another, that @p point is level with,
      /// or the last if it's past them.
      KRYS_NODISCARD static const layout::BoxFragment *ChildAcross(const layout::BoxFragment &fragment,
                                                                   LayoutPoint point) noexcept
      {
        auto writingMode = fragment.GeneratingBox->Style().GetWritingMode();
        auto isHorizontal = writingMode.IsHorizontal();
        auto isFlipped = writingMode.IsBlockFlipped() && !isHorizontal;
        auto width = fragment.BorderBoxRect.Width();
        auto across = isHorizontal ? point.Y() : isFlipped ? width - point.X() : point.X();
        auto topOf = [&](const LayoutRect &rect)
        {
          return isHorizontal ? rect.Y() : isFlipped ? width - rect.MaxX() : rect.X();
        };
        auto isCandidate = [](const layout::BoxFragment &child)
        {
          return child.BorderBoxRect.Height() > 0_lu && IsVisible(child)
                 && !child.GeneratingBox->IsOutOfFlowPositioned() && !child.GeneratingBox->IsListMarkerBox();
        };
        const layout::BoxFragment *last = nullptr;
        const layout::BoxFragment *level = nullptr;
        for (const auto &child : fragment.Children)
        {
          if (!isCandidate(child))
          {
            continue;
          }
          last = &child;
          const auto &rect = child.BorderBoxRect;
          auto bottom = topOf(rect) + (isHorizontal ? rect.Height() : rect.Width());
          if (!level && (across < bottom || (isFlipped && across == bottom)))
          {
            level = &child;
          }
        }
        auto isPastLast =
          last
          && (across > topOf(last->BorderBoxRect) || (!isFlipped && across == topOf(last->BorderBoxRect)));
        return isPastLast ? last : level;
      }

      /// @brief The child of @p fragment whose content box is closest to @p point.
      KRYS_NODISCARD static const layout::BoxFragment *ClosestChild(const layout::BoxFragment &fragment,
                                                                    LayoutPoint point) noexcept
      {
        const layout::BoxFragment *closest = nullptr;
        auto shortest = 0.f;
        for (const auto &child : fragment.Children)
        {
          const auto &box = *child.GeneratingBox;
          if (!IsVisible(child)
              || (child.Children.empty() && child.Lines.empty() && !box.IsInlineLevelBox()
                  && !box.IsBlockContainer()))
          {
            continue;
          }
          auto content = child.ContentBoxRect;
          content.MoveBy(child.BorderBoxRect.Location());
          auto x = std::max({content.X() - point.X(), point.X() - content.MaxX(), 0_lu}).ToFloat();
          auto y = std::max({content.Y() - point.Y(), point.Y() - content.MaxY(), 0_lu}).ToFloat();
          if (auto distance = x * x + y * y; !closest || distance < shortest)
          {
            closest = &child;
            shortest = distance;
          }
        }
        return closest;
      }
    };
  }

  namespace
  {
    /// @brief The position in @p node, SVG text or an element holding some, closest to @p inView, in the
    /// view: before or after the character whose cell is.
    KRYS_NODISCARD VisiblePosition PositionInSVGText(const painting::FragmentPlacement &placement,
                                                     const Node &node, PointF inView) noexcept
    {
      const auto *element = Is<Text>(node) ? node.ParentElement() : DynamicDowncast<Element>(node);
      auto fragments = element ? placement.FragmentsOf(*element) : Span<const painting::PlacedFragment> {};
      const auto *svg = fragments.empty() ? nullptr : fragments.front().SVG;
      const auto *svgText = svg ? svg->TextPart.Text : nullptr;
      auto point = svgText ? placement.FromView(fragments.front(), inView) : Maybe<PointF> {};
      if (!point)
      {
        return {};
      }
      const auto &tree = placement.Tree();
      auto closest = VisiblePosition {};
      auto shortest = Maybe<float> {};
      for (auto index = svg->TextPart.FirstRun; index < svg->TextPart.EndRun; ++index)
      {
        const auto &run = svgText->Runs[index];
        const auto &item = svgText->FragmentOf(run);
        auto *text = painting::FragmentTextNode(tree, *item.GeneratingBox);
        if (!text || (Is<Text>(node) && text != &node))
        {
          continue;
        }
        auto runStart = tree.TextOffset(*item.GeneratingBox) + item.TextStart;
        for (const auto &character : run.Characters)
        {
          if (character.IsEllipsis || character.IsHidden)
          {
            continue;
          }
          auto cell = svgText->CellOf(run, character);
          auto x = std::max({cell.X() - point->X(), point->X() - cell.MaxX(), 0.f});
          auto y = std::max({cell.Y() - point->Y(), point->Y() - cell.MaxY(), 0.f});
          auto distance = x * x + y * y;
          if (shortest && distance >= *shortest)
          {
            continue;
          }
          shortest = distance;
          auto isLeft = point->X() < cell.X() + cell.Width() / 2;
          auto isAfter = isLeft == (item.Direction == text::TextDirection::RTL);
          auto offset = static_cast<uint32>(runStart + (isAfter ? character.End : character.Start));
          closest = VisiblePosition(CreateDeprecatedLegacyPosition(ShareRefPtr(text), offset),
                                    isAfter ? Affinity::Upstream : Affinity::Downstream);
        }
      }
      return closest;
    }
  }

  VisiblePosition PositionInChildAt(const painting::FragmentPlacement &placement,
                                    const layout::BoxFragment &container, const layout::Box &box,
                                    LayoutPoint point) noexcept
  {
    auto child = std::ranges::find_if(container.Children, [&](const layout::BoxFragment &other)
                                      { return other.GeneratingBox.get() == &box; });
    return child == container.Children.end() ? VisiblePosition {}
                                             : PositionFinder(placement).InChild(container, *child, point);
  }

  VisiblePosition PositionAtPoint(const Node &node, const HitTestResult &result) noexcept
  {
    return PositionAtPoint(node, PointF(result.PointInInnerNodeFrame()), result.LocalPoint());
  }

  VisiblePosition PositionAtPoint(const Node &node, PointF pointInDocument,
                                  const LayoutPoint &localPoint) noexcept
  {
    const auto *placement = painting::PlacementOf(node);
    if (!placement)
    {
      auto *renderer = node.Renderer();
      return renderer ? renderer->VisiblePositionForPoint(localPoint, HitTestSource::User)
                      : VisiblePosition {};
    }
    if (IsRenderedLineBreak(node))
    {
      return VisiblePosition(PositionBeforeNode(const_cast<Node *>(&node)));
    }
    auto inView = pointInDocument - ToSizeF(PointF(node.NodeDocument().View()->GetScrollPosition()));
    // In whichever of its fragments is closest.
    const painting::PlacedFragment *closest = nullptr;
    auto point = PointF {};
    auto shortest = 0.f;
    for (const auto &placed : placement->FragmentsOf(node))
    {
      auto inSpace = placed.Column || placed.SVG ? Maybe<PointF> {} : placement->FromView(placed, inView);
      if (!inSpace)
      {
        continue;
      }
      auto x = std::max({placed.Rect.X() - inSpace->X(), inSpace->X() - placed.Rect.MaxX(), 0.f});
      auto y = std::max({placed.Rect.Y() - inSpace->Y(), inSpace->Y() - placed.Rect.MaxY(), 0.f});
      if (auto distance = x * x + y * y; !closest || distance < shortest)
      {
        closest = &placed;
        point = *inSpace;
        shortest = distance;
      }
    }
    if (!closest)
    {
      return PositionInSVGText(*placement, node, inView);
    }
    auto inBox = point - ToSizeF(closest->Rect.Location());
    auto finder = PositionFinder(*placement);
    if (!closest->Item)
    {
      return finder.InBox(*closest->Fragment, LayoutPoint(inBox));
    }
    // What's on a line is in its block container's lines.
    const auto &item = *closest->Item;
    inBox.MoveBy(item.GeneratingBox->IsInlineTextBox() ? PointF(item.TextLeft, item.TextTop)
                                                       : PointF(item.Rect.Location()));
    return finder.OnLines(*closest->Fragment, LayoutPoint(inBox));
  }
}
