#include "Krystal.Web/BoxLayout/Columns/ColumnFragments.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"

#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"

#include <algorithm>
#include <iterator>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  namespace
  {
    /// @brief Gives the inline boxes on the lines of a block container's fragments, @p lines being each
    /// column's, how much of them is in the others.
    void MeasureInlineBoxesInColumns(const List<List<LineFragment> *> &lines) noexcept
    {
      auto measure = [](auto &&columns, LayoutUnit InlineFragment::*length)
      {
        HashMap<const Box *, LayoutUnit> lengths;
        for (auto *column : columns)
        {
          auto lengthsBefore = lengths;
          for (auto &line : *column)
          {
            for (auto &item : line.Items)
            {
              // It has no piece on the line of a block inside it.
              const auto *box = item.GeneratingBox.get();
              if (line.HeldBlock || !box->IsInlineBox() || Is<InlineTextBox>(*box))
              {
                continue;
              }
              auto before = lengthsBefore.find(box);
              item.*length = before == lengthsBefore.end() ? 0_lu : before->second;
              lengths[box] += item.Rect.Width();
            }
          }
        }
      };
      measure(lines, &InlineFragment::LengthInColumnsBefore);
      measure(lines | std::views::reverse, &InlineFragment::LengthInColumnsAfter);
    }

    /// @brief The part of @p line, a block's inside an inline box, from @p top to @p bottom.
    KRYS_NODISCARD LineFragment PartOfHeldLine(LineFragment line, LayoutUnit top, LayoutUnit bottom) noexcept
    {
      auto cut = [&](LayoutRect &rect)
      {
        auto cutTop = std::clamp(rect.Y(), top, bottom);
        auto cutBottom = std::clamp(rect.MaxY(), cutTop, bottom);
        rect = LayoutRect(rect.X(), cutTop, rect.Width(), cutBottom - cutTop);
      };
      cut(line.LineBoxRect);
      cut(line.RootInlineBoxRect);
      cut(line.ScrollableOverflow);
      line.ContentTop = std::clamp(line.ContentTop, top, bottom);
      line.ContentBottom = std::clamp(line.ContentBottom, top, bottom);
      for (auto &item : line.Items)
      {
        cut(item.Rect);
      }
      return line;
    }

    /// @brief Moves @p rect, in the coordinates of a whole box, to those of the fragment that starts @p
    /// before down it.
    void MoveToFragment(Maybe<LayoutRect> &rect, LayoutUnit before) noexcept
    {
      if (rect)
      {
        rect->Move(0_lu, -before);
      }
    }

    /// @brief Leaves in @p fragment, one of a table's, @p before down it, the part of the table's collapsed
    /// borders that's in it.
    void CutCollapsedBorders(BoxFragment &fragment, LayoutUnit before) noexcept
    {
      if (fragment.RareData().CollapsedBorders.empty())
      {
        return;
      }
      auto height = fragment.BorderBoxRect.Height();
      std::erase_if(fragment.EnsureRareData().CollapsedBorders,
                    [&](CollapsedBorderLine &line)
                    {
                      line.Rect.Move(0_lu, -before);
                      auto &rect = line.Rect;
                      if (line.Side == BoxSide::Top || line.Side == BoxSide::Bottom)
                      {
                        auto middle = rect.Y() + rect.Height() / 2;
                        return (middle < 0 && !fragment.IsFirstForBox)
                               || (middle >= height && !fragment.IsLastForBox);
                      }
                      auto top = fragment.IsFirstForBox ? rect.Y() : std::max(rect.Y(), 0_lu);
                      auto bottom = fragment.IsLastForBox ? rect.MaxY() : std::min(rect.MaxY(), height);
                      rect = LayoutRect(rect.X(), top, rect.Width(), std::max(0_lu, bottom - top));
                      return bottom <= top;
                    });
    }

    KRYS_NODISCARD bool ClipsBlockOverflow(const Box &box) noexcept
    {
      const auto &style = box.Style();
      auto overflow = style.GetWritingMode().IsHorizontal() ? style.OverflowY() : style.OverflowX();
      return overflow != css::computed::Overflow::Visible;
    }

    /// @brief Whether absolutely positioned boxes in @p fragment are contained by something around @p box,
    /// which doesn't clip them.
    KRYS_NODISCARD bool HasBoxContainedOutside(const BoxFragment &fragment, const Box &box) noexcept
    {
      return std::ranges::any_of(fragment.Children,
                                 [&](const BoxFragment &child)
                                 {
                                   if (child.GeneratingBox->IsOutOfFlowPositioned())
                                   {
                                     const Box *container = &child.GeneratingBox->OutOfFlowContainingBlock();
                                     while (container != &box && !Is<InitialContainingBlock>(*container))
                                     {
                                       container = &container->Parent();
                                     }
                                     if (container != &box)
                                     {
                                       return true;
                                     }
                                   }
                                   return HasBoxContainedOutside(child, box);
                                 });
    }

    /// @brief Whether absolutely positioned boxes show in @p fragment, one in a column, or are it.
    KRYS_NODISCARD bool ShowsOutOfFlowBox(const BoxFragment &fragment) noexcept
    {
      auto height = fragment.BorderBoxRect.Height();
      if (fragment.GeneratingBox->IsOutOfFlowPositioned() && height > 0)
      {
        return true;
      }
      return (height > 0 || !ClipsBlockOverflow(*fragment.GeneratingBox))
             && std::ranges::any_of(fragment.Children, ShowsOutOfFlowBox);
    }

    /// @brief Leaves in @p fragment, one of a multi-column container's, @p before down it, the part of the
    /// container's column sets that's in it.
    void CutColumnSets(BoxFragment &fragment, LayoutUnit before) noexcept
    {
      if (fragment.RareData().ColumnSets.empty())
      {
        return;
      }
      auto height = fragment.BorderBoxRect.Height();
      std::erase_if(fragment.EnsureRareData().ColumnSets,
                    [&](ColumnSetFragment &set)
                    {
                      auto top = std::max(set.Top - before, 0_lu);
                      auto bottom = std::min(set.Top - before + set.ColumnHeight, height);
                      if (set.Top - before + set.ColumnHeight > height)
                      {
                        set.RuleOverflow = 0_lu;
                      }
                      set.Top = top;
                      set.ColumnHeight = bottom - top;
                      return bottom <= top;
                    });
    }
  }

  ColumnFragmentBuilder::ColumnFragmentBuilder(const ColumnFlow &flow, const ColumnPlacements &placements,
                                               LayoutUnit contentTop, LayoutUnit columnStep,
                                               MonolithicTest isMonolithic,
                                               ScrollableOverflowOf scrollableOverflowOf) noexcept
      : _flow(flow), _placements(placements), _contentTop(contentTop), _columnStep(columnStep),
        _isMonolithic(krys::move(isMonolithic)), _scrollableOverflowOf(krys::move(scrollableOverflowOf))
  {
    for (size_t setIndex = 0; setIndex < _flow.Sets().size(); ++setIndex)
    {
      _firstColumns.push_back(_columns.size());
      const auto &set = _flow.Sets()[setIndex];
      for (uint32 index = 0; index < std::max(set.ColumnCount(), set.LaidOutColumnCount); ++index)
      {
        AddColumn(setIndex, index);
      }
    }
  }

  void ColumnFragmentBuilder::Build(BoxFragment &multicol, List<Maybe<BoxFragment>> spanners) noexcept
  {
    // How many columns each set has rules between: up to the last that shows something.
    List<size_t> ruledColumns;
    for (const auto &set : _flow.Sets())
    {
      ruledColumns.push_back(set.ColumnCount());
    }
    auto firstColumn = size_t {0};
    auto contents = BreakContent(*multicol.GeneratingBox, std::exchange(multicol.Children, {}),
                                 std::exchange(multicol.Lines, {}), -_contentTop, firstColumn);
    for (size_t column = 0, set = 0; column < _columns.size(); ++column)
    {
      if (set < _firstColumns.size() && _firstColumns[set] == column)
      {
        if (auto &spanner = spanners[set])
        {
          multicol.Children.push_back(krys::move(*spanner));
        }
        ++set;
      }
      if (column >= contents.size())
      {
        continue;
      }
      if (std::ranges::any_of(contents[column].Children, ShowsOutOfFlowBox))
      {
        auto &ruled = ruledColumns[set - 1];
        ruled = std::max(ruled, column - _firstColumns[set - 1] + 1);
      }
      for (auto &child : contents[column].Children)
      {
        child.BorderBoxRect.Move(_columns[column].Offset);
        child.EnsureRareData().ColumnRowTop = _columns[column].Offset.Height();
        multicol.Children.push_back(krys::move(child));
      }
      for (auto &line : contents[column].Lines)
      {
        line.MoveBy(_columns[column].Offset);
        line.ColumnRowTop = _columns[column].Offset.Height();
        multicol.Lines.push_back(krys::move(line));
      }
    }
    // Each set's last row has the columns that the others haven't.
    auto row = size_t {0};
    for (size_t set = 0; set < _firstColumns.size(); ++set)
    {
      const auto &rows = _flow.Sets()[set];
      row += rows.FullRows.size();
      auto end = set + 1 < _firstColumns.size()
                   ? _firstColumns[set + 1]
                   : std::max(_firstColumns[set] + rows.ColumnCount(), contents.size());
      auto &lastRow = multicol.EnsureRareData().ColumnSets[row++];
      lastRow.ColumnCount = static_cast<uint32>(end - _firstColumns[set]) - rows.ColumnsBeforeLastRow();
      lastRow.RuledColumnCount = static_cast<uint32>(ruledColumns[set]) - rows.ColumnsBeforeLastRow();
      if (ruledColumns[set] > rows.ColumnCount())
      {
        lastRow.RuleOverflow = std::max(rows.ColumnHeight - lastRow.ColumnHeight, 0_lu);
      }
    }
  }

  ColumnPlacements::Baselines ColumnFragmentBuilder::ColumnBaselines() noexcept
  {
    auto baselines = ColumnPlacements::Baselines {};
    auto add = [&](const ColumnPlacements::Baselines &added, size_t column)
    {
      auto inContainer = [&](LayoutUnit baseline)
      {
        return baseline - _columns[column].FlowTop + _columns[column].Offset.Height();
      };
      if (added.First)
      {
        auto first = inContainer(*added.First);
        baselines.First = std::min(baselines.First.value_or(first), first);
      }
      if (added.Last)
      {
        auto last = inContainer(*added.Last);
        baselines.Last = std::max(baselines.Last.value_or(last), last);
      }
      if (added.Inline)
      {
        auto inlineBaseline = inContainer(*added.Inline);
        baselines.Inline = std::max(baselines.Inline.value_or(inlineBaseline), inlineBaseline);
      }
    };
    for (const auto &[box, block] : _placements.Blocks)
    {
      add({.First = block.ContentBaselines.First}, FirstColumnOf(*box, block));
      add({.Last = block.ContentBaselines.Last, .Inline = block.ContentBaselines.Inline},
          IndexOf(block.Last));
    }
    for (const auto &[box, lines] : _placements.Lines)
    {
      for (const auto &line : lines)
      {
        if (line.Column)
        {
          add(line.ContentBaselines, IndexOf(*line.Column));
        }
      }
    }
    return baselines;
  }

  void ColumnFragmentBuilder::AddColumn(size_t setIndex, uint32 index) noexcept
  {
    const auto &set = _flow.Sets()[setIndex];
    auto place = set.ColumnByIndex(index);
    auto bottom = place.Height ? place.FlowTop + place.Height : std::max(place.FlowTop, set.FlowBottom);
    auto before = set.ColumnsBeforeLastRow();
    auto indexInRow = index < before ? index % set.ColumnsPerRow : index - before;
    _columns.push_back({setIndex,
                        place.FlowTop,
                        bottom,
                        {_columnStep * static_cast<int32>(indexInRow), _contentTop + place.RowTop}});
  }

  size_t ColumnFragmentBuilder::IndexOf(ColumnFlow::Column column) noexcept
  {
    auto index = _firstColumns[column.Set] + column.Index;
    if (column.Set + 1 < _firstColumns.size())
    {
      return std::min(index, _firstColumns[column.Set + 1] - 1);
    }
    while (_columns.size() <= index)
    {
      AddColumn(_flow.Sets().size() - 1, static_cast<uint32>(_columns.size() - _firstColumns.back()));
    }
    return index;
  }

  size_t ColumnFragmentBuilder::ColumnAt(LayoutUnit offset) noexcept
  {
    const auto &sets = _flow.Sets();
    auto index = sets.size() - 1;
    while (index && offset < sets[index].FlowTop)
    {
      --index;
    }
    return IndexOf({index, sets[index].ColumnAt(offset).Index});
  }

  size_t ColumnFragmentBuilder::ColumnEndingAt(LayoutUnit offset, size_t first) noexcept
  {
    return offset > _columns[first].FlowTop ? std::max(first, ColumnAt(offset - LayoutUnit::FromRawValue(1)))
                                            : first;
  }

  bool ColumnFragmentBuilder::HasBrokenOutOfFlowBox(const BoxFragment &fragment) const noexcept
  {
    return std::ranges::any_of(fragment.Children,
                               [&](const BoxFragment &child)
                               {
                                 const auto &box = *child.GeneratingBox;
                                 return (box.IsOutOfFlowPositioned() && FindBlock(box))
                                        || HasBrokenOutOfFlowBox(child);
                               });
  }

  const ColumnPlacements::Block *ColumnFragmentBuilder::FindBlock(const Box &box) const noexcept
  {
    auto block = _placements.Blocks.find(&box);
    return block == _placements.Blocks.end() ? nullptr : &block->second;
  }

  size_t ColumnFragmentBuilder::FirstColumnOf(const Box &box, const ColumnPlacements::Block &block) noexcept
  {
    auto first = IndexOf(block.First);
    const auto &set = _flow.Sets()[block.First.Set];
    if (!block.StartsWithContent || !set.ColumnHeight || block.First.Index + 1 >= set.ColumnCount()
        || block.Top < _columns[first].FlowBottom)
    {
      return first;
    }
    auto content = FirstColumnOfContent(box);
    return content ? std::max(first, *content) : first + (block.Bottom > block.Top ? 1 : 0);
  }

  Maybe<size_t> ColumnFragmentBuilder::FirstColumnOfContent(const Box &box) noexcept
  {
    if (auto lines = _placements.Lines.find(&box); lines != _placements.Lines.end())
    {
      for (const auto &line : lines->second)
      {
        if (line.Column)
        {
          return IndexOf(*line.Column);
        }
        if (const auto *block = line.HeldBlock ? FindBlock(*line.HeldBlock) : nullptr)
        {
          return FirstColumnOf(*line.HeldBlock, *block);
        }
      }
      return null;
    }
    const auto *element = DynamicDowncast<ElementBox>(box);
    for (const auto *child = element ? element->FirstChild() : nullptr; child; child = child->NextSibling())
    {
      if (const auto *block = FindBlock(*child))
      {
        return FirstColumnOf(*child, *block);
      }
    }
    return null;
  }

  List<ColumnFragmentBuilder::Piece> ColumnFragmentBuilder::Break(BoxFragment fragment,
                                                                  LayoutUnit containerTop, size_t firstColumn,
                                                                  Maybe<size_t> onlyColumn,
                                                                  const List<ClonedSpace> &around) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    auto rect = fragment.BorderBoxRect;
    const auto *block = FindBlock(box);
    auto relativeOffset = block ? block->RelativeOffset : LayoutSize {};
    auto top = block ? block->Top : containerTop + rect.Y();
    auto bottom = top + rect.Height();
    auto first = onlyColumn ? *onlyColumn
                 : block    ? FirstColumnOf(box, *block)
                            : std::max(firstColumn, ColumnAt(top));
    // What's all in one column can still have absolutely positioned boxes that go on in others.
    auto isInOneColumn = onlyColumn || _isMonolithic(box);
    auto isPinned = isInOneColumn && HasBrokenOutOfFlowBox(fragment);
    if (!isPinned && isInOneColumn)
    {
      auto pieceTop = top - _columns[first].FlowTop;
      fragment.BorderBoxRect.SetY(pieceTop + relativeOffset.Height());
      List<Piece> pieces;
      pieces.push_back({first, pieceTop, pieceTop + rect.Height(), krys::move(fragment)});
      return pieces;
    }

    auto last =
      isPinned ? first : std::max(first, block ? IndexOf(block->Last) : ColumnEndingAt(bottom, first));
    auto lastWithContent = last;
    if (!isPinned && block && block->EndBeforeSpanner)
    {
      bottom = *block->EndBeforeSpanner;
      last = ColumnEndingAt(bottom, first);
    }
    auto isCloned = !isPinned && block && block->ClonedAbove;
    auto aroundIt = around;
    if (!isPinned && block && !block->Skips.empty())
    {
      aroundIt.push_back({.Above = {}, .Below = {}, .LastColumn = last, .Skips = block->Skips});
    }
    auto within = aroundIt;
    // A table's captions below its box aren't cloned.
    auto captionsBelow = fragment.RareData().DecorationRect
                           ? std::max(rect.Height() - fragment.RareData().DecorationRect->MaxY(), 0_lu)
                           : 0_lu;
    auto clonedBelow = isCloned ? rect.Height() - fragment.ContentBoxRect.MaxY() - captionsBelow : 0_lu;
    if (isCloned)
    {
      within.push_back({.Above = *block->ClonedAbove, .Below = clonedBelow, .LastColumn = last});
    }
    // Absolutely positioned boxes in it can start in a column before it, which has nothing else of it.
    auto firstWithContent = first;
    auto contents = BreakContent(box, std::exchange(fragment.Children, {}), std::exchange(fragment.Lines, {}),
                                 top, firstWithContent, isPinned, within);
    contents.resize(std::max(contents.size(), lastWithContent - firstWithContent + 1));

    // What has nowhere to break in it makes what holds it as high in its column, unless that ends there.
    List<Piece> pieces;
    auto overflow = block && !isPinned ? block->Overflow : 0_lu;
    auto unbrokenHeight = 0_lu;
    for (size_t index = 0; index < contents.size(); ++index)
    {
      auto column = firstWithContent + index;
      const auto &flowColumn = _columns[column];
      auto spaceAbove = 0_lu;
      auto spaceBelowIt = 0_lu;
      auto firstContentTop = 0_lu;
      auto skipped = 0_lu;
      for (const auto &space : aroundIt)
      {
        for (const auto &skip : space.Skips)
        {
          skipped = skip.ColumnTop == flowColumn.FlowTop ? std::max(skipped, skip.Height) : skipped;
        }
        spaceAbove += column <= space.LastColumn ? space.Above : 0_lu;
        spaceBelowIt += column < space.LastColumn ? space.Below : 0_lu;
        firstContentTop += space.Above;
      }
      spaceAbove += skipped;
      firstContentTop += skipped;
      auto pieceTop = column < first    ? flowColumn.FlowBottom - flowColumn.FlowTop
                      : column == first ? top - flowColumn.FlowTop
                                        : spaceAbove;
      auto pieceBottom = pieceTop;
      if (column == last)
      {
        pieceBottom = std::max(pieceTop, bottom - flowColumn.FlowTop + overflow);
      }
      else if (column < last)
      {
        // It fills its column, or ends with its content before a spanner in it.
        auto flowBottom = flowColumn.FlowBottom;
        if (flowColumn.Set < _columns[last].Set)
        {
          flowBottom = std::min(flowBottom, _placements.ContentBottoms[flowColumn.Set + 1]);
        }
        auto flowHeight = flowBottom - flowColumn.FlowTop;
        auto columnBottom = std::max(pieceTop, flowHeight - spaceBelowIt);
        if (spaceBelowIt > 0)
        {
          // The flow always has some room for content.
          columnBottom = std::max(columnBottom, std::min(firstContentTop + 1_lu, flowHeight));
        }
        auto contentBottom = contents[index].Bottom;
        if (column == first)
        {
          contentBottom = std::max(contentBottom, pieceTop + fragment.ContentBoxRect.Y());
        }
        // What's in it can take room that's kept for what's cloned below, when there's none left.
        auto hasNoRoom = contentBottom > columnBottom && spaceBelowIt > 0;
        if (hasNoRoom)
        {
          columnBottom = std::max(columnBottom, std::min(contentBottom, flowHeight));
        }
        auto overflowHere = std::clamp(contentBottom - columnBottom, 0_lu, std::max(overflow, 0_lu));
        pieceBottom = columnBottom + overflowHere;
        overflow -= overflowHere;
        if (isCloned && pieceTop == spaceAbove)
        {
          // That goes for what's in it too, even if its own borders and padding are higher than the column.
          pieceBottom = std::max(pieceBottom, pieceTop + *block->ClonedAbove + 1_lu + clonedBelow);
        }
        if (isCloned && contentBottom + clonedBelow > pieceBottom)
        {
          pieceBottom = std::max(pieceBottom, contentBottom + clonedBelow);
        }
      }
      unbrokenHeight += pieceBottom - pieceTop;
      pieces.push_back({column, pieceTop, pieceBottom, {}});
    }

    auto before = 0_lu;
    const auto &contentBox = fragment.ContentBoxRect;
    auto spaceBelow = rect.Height() - contentBox.MaxY();
    for (size_t index = 0; index < pieces.size(); ++index)
    {
      auto &piece = pieces[index];
      auto height = piece.Bottom - piece.Top;
      auto isFirst = piece.Column == first;
      auto isLast = piece.Column == last;
      piece.Fragment = fragment;
      auto &part = piece.Fragment;
      auto columnsBefore = piece.Column > first ? piece.Column - first : 0;
      auto shift = block && columnsBefore && columnsBefore <= block->Shifts.size()
                     ? block->Shifts[columnsBefore - 1]
                     : 0_lu;
      part.BorderBoxRect =
        LayoutRect(rect.X() + shift, piece.Top + relativeOffset.Height(), rect.Width(), height);
      part.IsFirstForBox = fragment.IsFirstForBox && isFirst;
      part.IsLastForBox = fragment.IsLastForBox && isLast;
      auto isWhole = isCloned && piece.Column >= first && piece.Column <= last;
      auto contentTop = isFirst ? contentBox.Y() : isWhole ? *block->ClonedAbove : 0_lu;
      auto contentBottom = isLast ? height - spaceBelow : isWhole ? height - clonedBelow : height;
      part.ContentBoxRect = LayoutRect(contentBox.X(), contentTop, contentBox.Width(),
                                       std::max(0_lu, contentBottom - contentTop));
      if (isWhole)
      {
        // Each is decorated like a box of its own, but for a fieldset's legend.
        if (!isFirst)
        {
          if (part.HasRareData())
          {
            part.EnsureRareData().LegendGap = null;
            part.EnsureRareData().DecorationRect = null;
          }
          if (isLast && captionsBelow > 0)
          {
            part.EnsureRareData().DecorationRect =
              LayoutRect(fragment.RareData().DecorationRect->X(), 0_lu,
                         fragment.RareData().DecorationRect->Width(), height - captionsBelow);
          }
        }
        else if (part.RareData().DecorationRect)
        {
          part.EnsureRareData().DecorationRect->SetHeight(height - part.RareData().DecorationRect->Y()
                                                          - (isLast ? captionsBelow : 0_lu));
        }
        if (part.HasRareData())
        {
          auto &rare = part.EnsureRareData();
          MoveToFragment(rare.CellsBackgroundRect, before);
          for (auto &tableColumn : rare.TableColumns)
          {
            tableColumn.Rect.Move(0_lu, -before);
          }
        }
        CutCollapsedBorders(part, before);
        CutColumnSets(part, before);
      }
      else if (pieces.size() > 1)
      {
        if (!part.RareData().Unbroken)
        {
          part.EnsureRareData().Unbroken =
            UnbrokenBox {LayoutRect(0_lu, 0_lu, rect.Width(), unbrokenHeight),
                         LayoutRect(contentBox.X(), contentBox.Y(), contentBox.Width(),
                                    std::max(0_lu, unbrokenHeight - spaceBelow - contentBox.Y()))};
        }
        part.EnsureRareData().Unbroken->BorderBox.Move(0_lu, -before);
        part.EnsureRareData().Unbroken->ContentBox.Move(0_lu, -before);
        if (part.HasRareData())
        {
          auto &rare = part.EnsureRareData();
          MoveToFragment(rare.DecorationRect, before);
          MoveToFragment(rare.LegendGap, before);
          MoveToFragment(rare.CellsBackgroundRect, before);
          for (auto &tableColumn : rare.TableColumns)
          {
            tableColumn.Rect.Move(0_lu, -before);
          }
        }
        CutCollapsedBorders(part, before);
        CutColumnSets(part, before);
      }
      part.Children = krys::move(contents[index].Children);
      for (auto &child : part.Children)
      {
        child.BorderBoxRect.Move(0_lu, -piece.Top);
        if (child.RareData().ColumnRowTop)
        {
          *child.EnsureRareData().ColumnRowTop -= piece.Top;
        }
      }
      part.Lines = krys::move(contents[index].Lines);
      for (auto &line : part.Lines)
      {
        line.MoveBy({0_lu, -piece.Top});
        if (line.ColumnRowTop)
        {
          *line.ColumnRowTop -= piece.Top;
        }
      }
      before += height;
    }

    // What it clips below its end shows nothing in the columns after that.
    if (ClipsBlockOverflow(box))
    {
      while (pieces.size() > 1 && pieces.back().Column > last
             && !HasBoxContainedOutside(pieces.back().Fragment, box))
      {
        pieces.pop_back();
      }
    }

    List<List<LineFragment> *> lines;
    for (auto &piece : pieces)
    {
      if (!piece.Fragment.Lines.empty())
      {
        lines.push_back(&piece.Fragment.Lines);
      }
      piece.Fragment.ScrollableOverflow = _scrollableOverflowOf(piece.Fragment);
    }
    if (lines.size() > 1)
    {
      MeasureInlineBoxesInColumns(lines);
    }
    return pieces;
  }

  List<ColumnFragmentBuilder::Content>
    ColumnFragmentBuilder::BreakContent(const Box &box, List<BoxFragment> children, List<LineFragment> lines,
                                        LayoutUnit top, size_t &firstWithContent, bool isPinned,
                                        const List<ClonedSpace> &within) noexcept
  {
    auto first = firstWithContent;
    List<Content> contents;
    auto contentIn = [&](size_t column) -> Content &
    {
      if (column < firstWithContent)
      {
        List<Content> before(firstWithContent - column);
        std::ranges::move(contents, std::back_inserter(before));
        contents = krys::move(before);
        firstWithContent = column;
      }
      if (contents.size() <= column - firstWithContent)
      {
        contents.resize(column - firstWithContent + 1);
      }
      return contents[column - firstWithContent];
    };

    // Each line is in one column, with the atomic inline-level boxes on it.
    HashMap<const Box *, size_t> columnsOnLines;
    List<size_t> lineColumns;
    auto placements = _placements.Lines.find(&box);
    auto column = first;
    for (size_t index = 0; index < lines.size(); ++index)
    {
      const auto &line = lines[index];
      if (isPinned)
      {
        column = first;
      }
      else if (line.ColumnRowTop)
      {
        column = std::max(first, ColumnAt(top + *line.ColumnRowTop));
      }
      else if (placements == _placements.Lines.end())
      {
        column = std::max(first, ColumnAt(top + line.LineBoxRect.Y()));
      }
      else if (auto placed = placements->second[index].Column)
      {
        column = IndexOf(*placed);
      }
      else if (const auto *held = line.HeldBlock ? FindBlock(*line.HeldBlock) : nullptr)
      {
        column = IndexOf(held->Last);
      }
      lineColumns.push_back(column);
      for (const auto &item : line.Items)
      {
        if (item.GeneratingBox->IsAtomicInlineBox() || item.GeneratingBox->IsListMarkerBox())
        {
          columnsOnLines.insert_or_assign(item.GeneratingBox.get(), column);
        }
      }
    }

    // A block inside an inline box has the line that holds it in each of its columns.
    struct HeldPiece
    {
      size_t Column;
      LayoutUnit Bottom;
    };

    HashMap<const Box *, List<HeldPiece>> heldPieces;
    for (auto &child : children)
    {
      const auto &childBox = *child.GeneratingBox;
      auto isInFlow = childBox.IsInFlow();
      auto isHeld = isInFlow && childBox.IsBlockLevelBox() && childBox.Parent().IsInlineBox();
      auto onLine = columnsOnLines.find(&childBox);
      auto onlyColumn = onLine == columnsOnLines.end() ? Maybe<size_t> {} : onLine->second;
      // What a multi-column container in the flow has in a row of its columns stays with that.
      auto rowTop = child.RareData().ColumnRowTop;
      if (rowTop)
      {
        onlyColumn = std::max(first, ColumnAt(top + *rowTop));
      }
      if (childBox.IsOutOfFlowPositioned() && !FindBlock(childBox) && child.BorderBoxRect.Height() <= 0)
      {
        // Where one that something outside the columns contains would go: at the end of a column rather than
        // the start of the next, as in Chrome.
        onlyColumn = ColumnEndingAt(top + child.BorderBoxRect.Y(), first);
      }
      if (isPinned)
      {
        onlyColumn = childBox.IsOutOfFlowPositioned() && FindBlock(childBox) ? null : Maybe<size_t>(first);
      }
      auto isInFlowOfBox = !childBox.IsOutOfFlowPositioned();
      for (auto &piece :
           Break(krys::move(child), top, first, onlyColumn, isInFlowOfBox ? within : List<ClonedSpace> {}))
      {
        if (rowTop)
        {
          piece.Fragment.EnsureRareData().ColumnRowTop = top + *rowTop - _columns[piece.Column].FlowTop;
        }
        auto &content = contentIn(piece.Column);
        if (isInFlow)
        {
          content.Bottom = std::max(content.Bottom, piece.Bottom);
        }
        if (isHeld)
        {
          heldPieces[&childBox].push_back({piece.Column, piece.Bottom});
        }
        content.Children.push_back(krys::move(piece.Fragment));
      }
    }

    for (size_t index = 0; index < lines.size(); ++index)
    {
      auto &line = lines[index];
      auto held = line.HeldBlock ? heldPieces.find(line.HeldBlock.get()) : heldPieces.end();
      if (held != heldPieces.end())
      {
        for (const auto &piece : held->second)
        {
          const auto &flowColumn = _columns[piece.Column];
          auto part = line;
          part.MoveBy({0_lu, top - flowColumn.FlowTop});
          auto isLast = &piece == &held->second.back();
          // The margins above it may end the column before.
          auto partTop = std::max(part.LineBoxRect.Y(), 0_lu);
          auto partBottom = std::max(
            isLast ? part.LineBoxRect.MaxY() : flowColumn.FlowBottom - flowColumn.FlowTop, piece.Bottom);
          contentIn(piece.Column)
            .Lines.push_back(PartOfHeldLine(krys::move(part), partTop, std::max(partTop, partBottom)));
        }
        continue;
      }
      line.MoveBy({0_lu, top - _columns[lineColumns[index]].FlowTop});
      if (line.ColumnRowTop)
      {
        *line.ColumnRowTop += top - _columns[lineColumns[index]].FlowTop;
      }
      auto &content = contentIn(lineColumns[index]);
      content.Bottom = std::max(content.Bottom, line.LineBoxRect.MaxY());
      content.Lines.push_back(krys::move(line));
    }

    auto hasLinesBefore = false;
    for (auto &content : contents)
    {
      if (!content.Lines.empty())
      {
        content.Lines.front().IsFirstAfterColumnBreak = std::exchange(hasLinesBefore, true);
      }
    }
    return contents;
  }
}
