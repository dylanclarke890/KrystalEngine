#include "Krystal.Web/Editing/Selection/RenderedLine.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/InlineRunAndOffset.hpp"
#include "Krystal.Web/Editing/Selection/PositionAtPoint.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorTextBox.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestSource.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include <algorithm>
#include <cmath>
#include <ranges>

namespace krys::web
{
  namespace
  {
    /// @brief What @p box, on a line, is to editing: text aside.
    KRYS_NODISCARD RenderedLine::Leaf LeafOf(const layout::BoxTree &tree, const layout::Box &box) noexcept
    {
      auto leaf = RenderedLine::Leaf {};
      auto *node = box.IsListMarkerBox() ? nullptr : tree.GeneratingNode(box);
      leaf.Node = Is<PseudoElement>(node) ? nullptr : node;
      leaf.IsListMarker = box.IsListMarkerBox();
      leaf.IsLineBreak = box.IsLineBreakBox() && !box.IsWordBreakOpportunity();
      leaf.Type = leaf.IsLineBreak ? RenderedLine::LeafType::LineBreak
                  : box.IsAtomicInlineBox() || box.IsReplacedBox() || box.IsListMarkerBox()
                    ? RenderedLine::LeafType::AtomicBox
                    : RenderedLine::LeafType::Other;
      return leaf;
    }

    /// @brief Where @p position, among what's in a block container, is once it's at something.
    KRYS_NODISCARD Position MovedAcrossEditingBoundaries(Position position, bool downstream) noexcept
    {
      auto last = Position {};
      while (position != last)
      {
        last = position;
        position = downstream ? position.Downstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary)
                              : position.Upstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary);
      }
      return position;
    }

    /// @brief The leaf that @p isIt says so of on the line @p index of @p container.
    template <typename TIsIt>
    KRYS_NODISCARD RenderedLeaf FindOnLine(const RenderedLine &line, TIsIt &&isIt) noexcept
    {
      for (auto leaf = line.Leftmost(); leaf; leaf = leaf.Rightward())
      {
        if (isIt(leaf.Get()))
        {
          return leaf;
        }
      }
      return {};
    }

    /// @brief The index of the line of @p container that holds @p box, or null.
    KRYS_NODISCARD Maybe<size_t> LineHolding(const layout::BoxFragment &container,
                                             const layout::Box &box) noexcept
    {
      auto line =
        std::ranges::find_if(container.Lines,
                             [&](const layout::LineFragment &other)
                             {
                               return other.HeldBlock.get() == &box
                                      || std::ranges::any_of(other.Items, [&](const auto &item)
                                                             { return item.GeneratingBox.get() == &box; });
                             });
      return line == container.Lines.end() ? Maybe<size_t> {}
                                           : static_cast<size_t>(line - container.Lines.begin());
    }

    /// @brief Where a caret at @p offset, an edge of @p leaf, is to go on a line whose block runs in
    /// @p lineDirection. In a run of the other direction, each of its edges is beside text that's before or
    /// after all of it, so it goes where moving on from there carries on: at its other end, or if a run
    /// nested in its own is what's beside it, at the far end of that.
    KRYS_NODISCARD RenderedLeafAndOffset AtEdgeOfRun(const RenderedLeaf &leaf, uint32 offset,
                                                     text::TextDirection lineDirection) noexcept
    {
      auto isLeft = offset == leaf.LeftmostOffset();
      auto advance = [](const RenderedLeaf &from, bool leftward)
      {
        return leftward ? from.LeftwardIgnoringLineBreaks() : from.RightwardIgnoringLineBreaks();
      };
      auto level = leaf.BidiLevel();
      auto beside = advance(leaf, isLeft);
      if (leaf.Direction() == lineDirection || (beside && beside.BidiLevel() == level))
      {
        return {leaf, offset};
      }
      auto isNested = beside && beside.BidiLevel() > level;
      auto last = isNested ? beside : leaf;
      auto towardsLeft = isNested == isLeft;
      for (auto next = advance(last, towardsLeft);
           next && (isNested ? next.BidiLevel() > level : next.BidiLevel() >= level);
           next = advance(next, towardsLeft))
      {
        last = next;
      }
      if (!last.GetNode())
      {
        return {leaf, offset};
      }
      if (isNested)
      {
        return {last, isLeft ? last.RightmostOffset() : last.LeftmostOffset()};
      }
      return {last, isLeft == leaf.IsLeftToRight() ? last.End() : last.Start()};
    }

    /// @brief RenderedLeafAt for @p offset into @p text.
    KRYS_NODISCARD RenderedLeafAndOffset LeafInText(const painting::FragmentPlacement &placement,
                                                    const Text &text, uint32 offset,
                                                    Affinity affinity) noexcept
    {
      auto candidate = RenderedLeaf {};
      const layout::LineFragment *lastLine = nullptr;
      auto isLastLine = false;
      auto runs = placement.TextRunsOf(text);
      for (const auto &run : runs)
      {
        if (!run.Line || run.Line == lastLine)
        {
          continue;
        }
        lastLine = run.Line;
        isLastLine = run.Line == runs.back().Line;
        auto line = AdoptRef(*new RenderedLine(placement, *run.Container,
                                               static_cast<size_t>(run.Line - run.Container->Lines.data())));
        for (auto leaf = line->Leftmost(); leaf; leaf = leaf.Rightward())
        {
          if (leaf.GetNode() != &text || !leaf.IsText() || offset < leaf.Start() || offset > leaf.End()
              || (offset == leaf.End() && leaf.IsLineBreak()))
          {
            continue;
          }
          if (offset > leaf.Start() && offset < leaf.End())
          {
            return {leaf, offset};
          }
          // Where two meet on a line it's in the leftmost, whichever way they run, and where lines do, its
          // affinity says which it's on.
          if (candidate && candidate.Line().IsSameAs(*line))
          {
            continue;
          }
          auto isAtEnd = offset == leaf.End();
          auto next = isAtEnd ? leaf.Rightward() : RenderedLeaf {};
          if (isAtEnd != (affinity == Affinity::Downstream) || (next && next.IsLineBreak()))
          {
            return {leaf, offset};
          }
          candidate = leaf;
        }
      }
      if (candidate && isLastLine && affinity == Affinity::Downstream)
      {
        // What it wraps before may be in another element.
        auto next = candidate.NextInOrder();
        if (next ? next.IsText() && next.Get().Left <= candidate.Get().Left : true)
        {
          if (!next)
          {
            auto nextLine = candidate.Line().Next();
            next = nextLine ? nextLine->First() : RenderedLeaf {};
          }
          if (next && next.IsText() && next.GetNode() && next.GetNode() != &text)
          {
            return {next, next.Start()};
          }
        }
      }
      return {candidate, offset};
    }
  }

  Position PreferringEditable(const Position &position) noexcept
  {
    if (!position.DeprecatedNode()->HasEditableStyle())
    {
      for (const auto &candidate : {position.Downstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary),
                                    position.Upstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary)})
      {
        if (candidate.DeprecatedNode() && candidate.DeprecatedNode()->HasEditableStyle())
        {
          return candidate;
        }
      }
    }
    return position;
  }

  RenderedLine::RenderedLine(const inline_iterator::LineBoxIterator &lineBox) noexcept
      : _lineBox(lineBox), _isHorizontal(lineBox->IsHorizontal()), _height(lineBox->LogicalHeight())
  {
    for (auto box = lineBox->LineLeftmostLeafBox(); box; box.TraverseLineRightwardOnLine())
    {
      const auto &renderer = box->Renderer();
      _leaves.push_back({.Type = box->IsText()                                   ? LeafType::Text
                                 : renderer.IsBR()                               ? LeafType::LineBreak
                                 : renderer.IsBlockLevelReplacedOrAtomicInline() ? LeafType::AtomicBox
                                                                                 : LeafType::Other,
                         .Node = renderer.GetNode(),
                         .Start = box->MinimumCaretOffset(),
                         .End = box->MaximumCaretOffset(),
                         .IsLineBreak = box->IsLineBreak(),
                         .IsListMarker = renderer.IsRenderListMarker(),
                         .BidiLevel = static_cast<uint8>(box->BidiLevel()),
                         .Left = box->LogicalLeft(),
                         .Right = box->LogicalRight()});
    }
    OrderLeaves();
  }

  RenderedLine::RenderedLine(const painting::FragmentPlacement &placement,
                             const layout::BoxFragment &container, size_t index) noexcept
      : _placement(&placement), _container(&container), _index(index),
        _isHorizontal(container.GeneratingBox->Style().GetWritingMode().IsHorizontal())
  {
    const auto &tree = placement.Tree();
    const auto &line = container.Lines[index];
    _height = (_isHorizontal ? line.LineBoxRect.Height() : line.LineBoxRect.Width()).ToFloat();
    if (line.HeldBlock)
    {
      _leaves.push_back(LeafOf(tree, *line.HeldBlock));
    }
    for (const auto &item : line.Items)
    {
      const auto &box = *item.GeneratingBox;
      if (box.IsInlineBox() && !box.IsInlineTextBox() && !box.IsLineBreakBox())
      {
        continue;
      }
      auto leaf = LeafOf(tree, box);
      if (box.IsInlineTextBox())
      {
        leaf.Type = LeafType::Text;
        leaf.Node = painting::FragmentTextNode(tree, box);
        auto start = tree.TextOffset(box);
        leaf.Start = static_cast<uint32>(start + item.TextStart);
        leaf.End = static_cast<uint32>(start + item.TextEnd);
        if (item.TextStart == item.TextEnd)
        {
          leaf.IsLineBreak = true;
          if (const auto *text = DynamicDowncast<Text>(leaf.Node))
          {
            auto runs = placement.TextRunsOf(*text);
            auto run = std::ranges::find_if(runs, [&](const auto &other)
                                            { return other.Placed && other.Placed->Item == &item; });
            if (run != runs.end())
            {
              leaf.Start = run->Start;
              leaf.End = run->End;
            }
          }
        }
      }
      leaf.BidiLevel = item.BidiLevel;
      leaf.Left = item.LineLeft;
      leaf.Right = item.LineRight;
      _leaves.push_back(leaf);
    }
    OrderLeaves();
  }

  void RenderedLine::OrderLeaves() noexcept
  {
    // Undoes how each run was reversed, from the outermost.
    // https://www.unicode.org/reports/tr9/#L2
    _order = std::views::iota(size_t {0}, _leaves.size()) | std::ranges::to<List<size_t>>();
    auto highest = uint8 {0};
    auto lowestOdd = uint8 {255};
    for (const auto &leaf : _leaves)
    {
      highest = std::max(highest, leaf.BidiLevel);
      lowestOdd = leaf.BidiLevel % 2 ? std::min(lowestOdd, leaf.BidiLevel) : lowestOdd;
    }
    for (int32 level = lowestOdd; level <= highest; ++level)
    {
      auto isInRun = [&](size_t index)
      {
        return _leaves[index].BidiLevel >= level;
      };
      for (auto start = std::ranges::find_if(_order, isInRun); start != _order.end();)
      {
        auto end = std::find_if_not(start, _order.end(), isInRun);
        std::reverse(start, end);
        start = std::find_if(end, _order.end(), isInRun);
      }
    }
  }

  RenderedLeaf RenderedLine::Leftmost() const noexcept
  {
    return _leaves.empty() ? RenderedLeaf {} : RenderedLeaf(*this, 0);
  }

  RenderedLeaf RenderedLine::Rightmost() const noexcept
  {
    return _leaves.empty() ? RenderedLeaf {} : RenderedLeaf(*this, _leaves.size() - 1);
  }

  RenderedLeaf RenderedLine::First() const noexcept
  {
    return _order.empty() ? RenderedLeaf {} : RenderedLeaf(*this, _order.front());
  }

  RenderedLeaf RenderedLine::Last() const noexcept
  {
    return _order.empty() ? RenderedLeaf {} : RenderedLeaf(*this, _order.back());
  }

  RenderedLeaf RenderedLine::FirstWithNode() const noexcept
  {
    auto leaf = First();
    while (leaf && !leaf.GetNode())
    {
      leaf = leaf.NextInOrder();
    }
    return leaf;
  }

  RenderedLeaf RenderedLine::LastWithNode() const noexcept
  {
    auto leaf = Last();
    while (leaf && !leaf.GetNode())
    {
      leaf = leaf.PreviousInOrder();
    }
    return leaf;
  }

  RefPtr<const RenderedLine> RenderedLine::Previous() const noexcept
  {
    if (_container)
    {
      return _index
               ? RefPtr<const RenderedLine>(AdoptRef(*new RenderedLine(*_placement, *_container, _index - 1)))
               : nullptr;
    }
    auto previous = _lineBox->Previous();
    return previous ? RefPtr<const RenderedLine>(AdoptRef(*new RenderedLine(previous))) : nullptr;
  }

  RefPtr<const RenderedLine> RenderedLine::Next() const noexcept
  {
    if (_container)
    {
      return _index + 1 < _container->Lines.size()
               ? RefPtr<const RenderedLine>(AdoptRef(*new RenderedLine(*_placement, *_container, _index + 1)))
               : nullptr;
    }
    auto next = _lineBox->Next();
    return next ? RefPtr<const RenderedLine>(AdoptRef(*new RenderedLine(next))) : nullptr;
  }

  bool RenderedLine::IsSameAs(const RenderedLine &other) const noexcept
  {
    return _container || other._container ? _container == other._container && _index == other._index
                                          : _lineBox == other._lineBox;
  }

  float RenderedLine::InContainer(float lineDirectionPoint) const noexcept
  {
    if (!_container)
    {
      const auto &root = _lineBox->FormattingContextRoot();
      auto origin = root.LocalToAbsolute(PointF()) - ToSizeF(PointF(root.GetScrollPosition()));
      auto start = LayoutUnit(_isHorizontal ? origin.X() : origin.Y());
      return (LayoutUnit(lineDirectionPoint) - start).ToFloat();
    }
    // From where any of what's on it is placed.
    for (const auto &item : _container->Lines[_index].Items)
    {
      const auto &box = *item.GeneratingBox;
      const auto *node = box.IsInlineTextBox() ? painting::FragmentTextNode(_placement->Tree(), box)
                                               : _placement->Tree().GeneratingNode(box);
      if (!node)
      {
        continue;
      }
      for (const auto &placed : _placement->FragmentsOf(*node))
      {
        auto location = Maybe<PointF> {};
        if (placed.Item == &item)
        {
          location =
            box.IsInlineTextBox() ? PointF(item.TextLeft, item.TextTop) : PointF(item.Rect.Location());
        }
        else if (placed.IsBox() && placed.Parent == _container && &placed.GeneratingBox() == &box)
        {
          location = PointF(placed.Fragment->BorderBoxRect.Location());
        }
        if (location)
        {
          auto corner = placed.Rect.Location() - ToSizeF(*location);
          auto origin = _placement->ToView(placed, RectF(corner, SizeF {})).BoundingBox().Location();
          auto scroll = PointF(node->NodeDocument().View()->GetScrollPosition());
          return lineDirectionPoint - (_isHorizontal ? origin.X() + scroll.X() : origin.Y() + scroll.Y());
        }
      }
    }
    return lineDirectionPoint;
  }

  RenderedLeaf RenderedLine::ClosestLeafInContainer(float at, bool editableOnly) const noexcept
  {
    auto isEditable = [&](const RenderedLeaf &leaf)
    {
      return !editableOnly || (leaf && leaf.GetNode() && leaf.GetNode()->HasEditableStyle());
    };
    auto first = Leftmost();
    auto last = Rightmost();
    if (first != last)
    {
      if (first.IsLineBreak())
      {
        first = first.RightwardIgnoringLineBreaks();
      }
      else if (last.IsLineBreak())
      {
        last = last.LeftwardIgnoringLineBreaks();
      }
    }
    if (!first || (first == last && isEditable(first)))
    {
      return first;
    }
    auto closest = last;
    for (auto leaf = first; leaf; leaf = leaf.RightwardIgnoringLineBreaks())
    {
      if (leaf.Get().IsListMarker || !isEditable(leaf))
      {
        continue;
      }
      if (at < leaf.Get().Right)
      {
        return leaf;
      }
      closest = leaf;
    }
    return closest;
  }

  VisiblePosition RenderedLine::PositionAt(float lineDirectionPoint, bool editableOnly) const noexcept
  {
    auto at = InContainer(lineDirectionPoint);
    auto leaf = ClosestLeafInContainer(at, editableOnly);
    if (!leaf)
    {
      return {};
    }
    if (auto *node = leaf.GetNode(); node && EditingIgnoresContent(*node))
    {
      return PositionInParentBeforeNode(node);
    }
    auto across = _container ? _container->Lines[_index].ContentTop
                             : LayoutUnit(inline_iterator::ContentStartInBlockDirection(*_lineBox));
    auto point = _isHorizontal ? LayoutPoint(LayoutUnit(at), across) : LayoutPoint(across, LayoutUnit(at));
    if (_container)
    {
      return PositionInContainerAt(at, point, editableOnly);
    }
    auto box = inline_iterator::ClosestBoxForHorizontalPosition(*_lineBox, at, editableOnly);
    if (!box)
    {
      return {};
    }
    auto &renderer = const_cast<RenderObject &>(box->Renderer());
    const auto *renderBox = DynamicDowncast<RenderBox>(renderer);
    return renderer.VisiblePositionForPoint(point - (renderBox ? renderBox->LocationOffset() : LayoutSize {}),
                                            HitTestSource::Script);
  }

  VisiblePosition RenderedLine::PositionInContainerAt(float at, LayoutPoint point,
                                                      bool editableOnly) const noexcept
  {
    auto leaf = ClosestLeafInContainer(at, editableOnly);
    if (!leaf)
    {
      return {};
    }
    auto *node = leaf.GetNode();
    if (!node)
    {
      // Generated content is beside the first thing after it, or else before it.
      auto next = leaf;
      while (next && !next.GetNode())
      {
        next = next.NextInOrder();
      }
      auto other = next;
      for (other = next ? next : leaf; other && !other.GetNode();)
      {
        other = other.PreviousInOrder();
      }
      return other ? VisiblePosition(PreferringEditable(CreateDeprecatedLegacyPosition(
                       ShareRefPtr(other.GetNode()), next ? other.Start() : other.End())))
                   : VisiblePosition {};
    }
    if (leaf.IsBR())
    {
      return VisiblePosition(PositionBeforeNode(node));
    }
    if (!leaf.IsText())
    {
      const auto *box = _placement->Tree().BoxOf(*node);
      return box ? PositionInChildAt(*_placement, *_container, *box, point) : VisiblePosition {};
    }
    if (leaf.IsLineBreak())
    {
      return VisiblePosition(Position(ShareRefPtr(&Downcast<Text>(*node)), leaf.Start()));
    }
    // The position whose edge is closest.
    const auto &tree = _placement->Tree();
    const auto &items = _container->Lines[_index].Items;
    auto item = std::ranges::find_if(
      items,
      [&](const layout::InlineFragment &other)
      {
        return other.GeneratingBox->IsInlineTextBox()
               && painting::FragmentTextNode(tree, *other.GeneratingBox) == node
               && tree.TextOffset(*other.GeneratingBox) + other.TextStart == leaf.Start();
      });
    auto rect = RectF(PointF(item->TextLeft, item->TextTop), SizeF(item->Rect.Size()));
    auto length = static_cast<uint32>(item->Run().Length());
    auto isLtr = item->Run().Ltr();
    auto edgeAt = [&](uint32 offset)
    {
      auto end = painting::FragmentTextOffset(tree, *item, offset, length, 0, length);
      auto part = isLtr ? painting::FragmentTextPartRect(*item, rect, 0, end)
                        : painting::FragmentTextPartRect(*item, rect, end, length);
      return _isHorizontal                                     ? part.MaxX()
             : item->Style().GetWritingMode().IsLineOverLeft() ? part.Y()
                                                               : part.MaxY();
    };
    auto closest = leaf.Start();
    auto distance = std::abs(edgeAt(closest) - at);
    for (auto offset = closest; offset < leaf.End();)
    {
      offset =
        std::min(leaf.End(), static_cast<uint32>(NextCharacterOffset(*node, static_cast<int32>(offset))));
      if (auto other = std::abs(edgeAt(offset) - at); other < distance)
      {
        distance = other;
        closest = offset;
      }
    }
    auto placed = RenderedLeafAndOffset {leaf, closest};
    if (closest == leaf.Start() || closest == leaf.End())
    {
      placed =
        AtEdgeOfRun(leaf, closest, _container->GeneratingBox->Style().GetWritingMode().BidiDirection());
    }
    // It stays on this line, unless it's at the start of something.
    auto isBesideAnother = at <= leaf.Get().Left && leaf.Leftward();
    auto affinity =
      placed.Offset > placed.Leaf.Start() && !isBesideAnother ? Affinity::Upstream : Affinity::Downstream;
    return VisiblePosition(
      PreferringEditable(CreateDeprecatedLegacyPosition(ShareRefPtr(placed.Leaf.GetNode()), placed.Offset)),
      affinity);
  }

  utf8_string RenderedLeaf::OriginalText() const noexcept
  {
    const auto *text = DynamicDowncast<Text>(GetNode());
    return text ? utf8_string(utf8_stringview(text->Data()).substr(Start(), End() - Start()))
                : utf8_string {};
  }

  RenderedLeaf RenderedLeaf::Leftward() const noexcept
  {
    return _index ? RenderedLeaf(*_line, _index - 1) : RenderedLeaf {};
  }

  RenderedLeaf RenderedLeaf::Rightward() const noexcept
  {
    return _index + 1 < _line->_leaves.size() ? RenderedLeaf(*_line, _index + 1) : RenderedLeaf {};
  }

  RenderedLeaf RenderedLeaf::LeftwardIgnoringLineBreaks() const noexcept
  {
    auto leaf = Leftward();
    while (leaf && leaf.IsLineBreak())
    {
      leaf = leaf.Leftward();
    }
    return leaf;
  }

  RenderedLeaf RenderedLeaf::RightwardIgnoringLineBreaks() const noexcept
  {
    auto leaf = Rightward();
    while (leaf && leaf.IsLineBreak())
    {
      leaf = leaf.Rightward();
    }
    return leaf;
  }

  RenderedLeaf RenderedLeaf::PreviousInOrder() const noexcept
  {
    const auto &order = _line->_order;
    auto at = std::ranges::find(order, _index);
    return at != order.begin() ? RenderedLeaf(*_line, *(at - 1)) : RenderedLeaf {};
  }

  RenderedLeaf RenderedLeaf::NextInOrder() const noexcept
  {
    const auto &order = _line->_order;
    auto at = std::ranges::find(order, _index) + 1;
    return at != order.end() ? RenderedLeaf(*_line, *at) : RenderedLeaf {};
  }

  RenderedLeafAndOffset RenderedLeafAt(const Position &position, Affinity affinity) noexcept
  {
    const auto *node = position.DeprecatedNode();
    auto offset = static_cast<uint32>(position.DeprecatedEditingOffset());
    if (!node)
    {
      return {{}, offset};
    }
    const auto *placement = painting::PlacementOf(*node);
    if (!placement)
    {
      auto [box, boxOffset] = position.GetInlineBoxAndOffset(affinity);
      if (!box)
      {
        return {{}, boxOffset};
      }
      auto line = AdoptRef(*new RenderedLine(box->GetLineBox()));
      auto leaf = line->Leftmost();
      for (auto other = box->GetLineBox()->LineLeftmostLeafBox(); other && other != box;
           other.TraverseLineRightwardOnLine())
      {
        leaf = leaf.Rightward();
      }
      return {leaf, boxOffset};
    }
    if (const auto *text = DynamicDowncast<Text>(*node))
    {
      return LeafInText(*placement, *text, offset, affinity);
    }
    if (IsRenderedLineBreak(*node) && offset)
    {
      return {{}, offset};
    }
    if (CanHaveChildrenForEditing(*node) && IsRenderedAsBlockContainer(*node) && HasRenderedContent(*node))
    {
      // One that looks the same, but may not be as editable.
      auto equivalent = MovedAcrossEditingBoundaries(position, true);
      if (equivalent == position)
      {
        equivalent = MovedAcrossEditingBoundaries(position, false);
        if (equivalent == position || MovedAcrossEditingBoundaries(equivalent, true) == position)
        {
          return {{}, offset};
        }
      }
      return RenderedLeafAt(equivalent, Affinity::Upstream);
    }
    const auto *box = placement->Tree().BoxOf(*node);
    auto fragments = placement->FragmentsOf(*node);
    if (!box || fragments.empty())
    {
      return {{}, offset};
    }
    const auto *container = box->IsLineBreakBox()       ? fragments.front().Fragment
                            : fragments.front().IsBox() ? fragments.front().Parent
                                                        : nullptr;
    auto index = container ? LineHolding(*container, *box) : Maybe<size_t> {};
    if (!index)
    {
      return {{}, offset};
    }
    auto line = AdoptRef(*new RenderedLine(*placement, *container, *index));
    return {FindOnLine(*line, [&](const RenderedLine::Leaf &leaf) { return leaf.Node == node; }), offset};
  }
}
