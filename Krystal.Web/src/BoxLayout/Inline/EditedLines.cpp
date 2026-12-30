#include "Krystal.Web/BoxLayout/Inline/EditedLines.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

#include <algorithm>

namespace krys::web::layout
{
  namespace
  {
    /// @brief Lists what's in @p box.
    /// @return Whether that's only text and forced line breaks.
    KRYS_NODISCARD bool ListTextAndLineBreaks(const ElementBox &box, List<const Box *> &boxes) noexcept
    {
      for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        const auto *text = DynamicDowncast<InlineTextBox>(*child);
        if (text ? text->IsCombined() || text->FirstLineText() || text->Content().empty()
                 : !child->IsLineBreakBox() || child->IsWordBreakOpportunity() || !child->IsInFlow())
        {
          return false;
        }
        boxes.push_back(child);
      }
      return !boxes.empty();
    }

    KRYS_NODISCARD bool AreSameButForText(const Box &a, const Box &b) noexcept
    {
      return a.IsInlineTextBox() == b.IsInlineTextBox() && a.Style() == b.Style();
    }

    KRYS_NODISCARD bool AreSameContent(const Box &a, const Box &b) noexcept
    {
      return AreSameButForText(a, b)
             && (!a.IsInlineTextBox()
                 || Downcast<InlineTextBox>(a).Content() == Downcast<InlineTextBox>(b).Content());
    }

    /// @brief Whether lines in @p style go only by where they start and what follows.
    KRYS_NODISCARD bool HasLinesApart(const css::ComputedStyle &style) noexcept
    {
      return style.GetWritingMode().IsHorizontal() && !style.GetWritingMode().IsBlockFlipped()
             && style.GetWritingMode().IsBidiLTR()
             // A word is broken by all of it.
             && style.Hyphens() != css::computed::Hyphens::Auto;
    }
  }

  Maybe<EditedLines> EditedLines::Find(const ElementBox &oldBox, const BoxFragment &oldFragment,
                                       const ElementBox &box, LayoutUnit width,
                                       LayoutPoint contentTopLeft) noexcept
  {
    auto lines = EditedLines {};
    if (oldFragment.Lines.empty() || oldFragment.ContentBoxRect.Location() != contentTopLeft
        || oldFragment.ContentBoxRect.Width() != width || !HasLinesApart(box.Style())
        || &box.FirstLineStyle() != &box.Style() || box.Style() != oldBox.Style()
        || !ListTextAndLineBreaks(oldBox, lines._oldBoxes) || !ListTextAndLineBreaks(box, lines._boxes))
    {
      return null;
    }
    lines._oldFragment = &oldFragment;
    lines._contentTop = contentTopLeft.Y().ToFloat();

    HashMap<const Box *, size_t> oldIndexes;
    for (size_t index = 0; index < lines._oldBoxes.size(); ++index)
    {
      oldIndexes.insert_or_assign(lines._oldBoxes[index], index);
    }
    lines._oldStarts.reserve(oldFragment.Lines.size());
    for (const auto &line : oldFragment.Lines)
    {
      if (line.HeldBlock || line.ColumnRowTop || line.IsFirstAfterColumnBreak)
      {
        return null;
      }
      auto &start = lines._oldStarts.emplace_back();
      for (const auto &item : line.Items)
      {
        const auto index = oldIndexes.find(item.GeneratingBox.get());
        if (index == oldIndexes.end() || item.Shaped)
        {
          return null;
        }
        if (&item != &line.Items.front())
        {
          continue;
        }
        // A preserved line feed is part of its text box's, but doesn't say where.
        const auto isText = item.GeneratingBox->IsInlineTextBox();
        if (!isText || item.TextEnd > item.TextStart)
        {
          start = Position {index->second, isText ? item.TextStart : 0};
        }
      }
    }
    lines.Compare();

    // The line that the first change is on, and one before that.
    size_t changed = 0;
    for (size_t index = 0; index < lines._oldStarts.size(); ++index)
    {
      if (lines._oldStarts[index] && *lines._oldStarts[index] <= lines._start)
      {
        changed = index;
      }
    }
    lines._linesBefore = changed ? changed - 1 : 0;
    while (lines._linesBefore && !lines._oldStarts[lines._linesBefore])
    {
      --lines._linesBefore;
    }
    return lines;
  }

  void EditedLines::Compare() noexcept
  {
    const auto shortest = std::min(_oldBoxes.size(), _boxes.size());
    size_t before = 0;
    while (before < shortest && AreSameContent(*_oldBoxes[before], *_boxes[before]))
    {
      ++before;
    }
    size_t after = 0;
    while (after < shortest - before
           && AreSameContent(*_oldBoxes[_oldBoxes.size() - after - 1], *_boxes[_boxes.size() - after - 1]))
    {
      ++after;
    }
    _start = {before, 0};
    _oldEnd = {_oldBoxes.size() - after, 0};
    _end = {_boxes.size() - after, 0};
    if (_oldEnd.Box != before + 1 || _end.Box != before + 1 || !_boxes[before]->IsInlineTextBox()
        || !AreSameButForText(*_oldBoxes[before], *_boxes[before]))
    {
      return;
    }
    // Only part of one box's text has.
    const auto &oldText = Downcast<InlineTextBox>(*_oldBoxes[before]).Content();
    const auto &text = Downcast<InlineTextBox>(*_boxes[before]).Content();
    const auto shortestText = std::min(oldText.size(), text.size());
    size_t start = std::ranges::mismatch(oldText, text).in1 - oldText.begin();
    while (start
           && ((start < oldText.size() && text::IsTrailingUTF8(oldText[start]))
               || (start < text.size() && text::IsTrailingUTF8(text[start]))))
    {
      --start;
    }
    size_t end = 0;
    while (end < shortestText - start && oldText[oldText.size() - end - 1] == text[text.size() - end - 1])
    {
      ++end;
    }
    while (end && text::IsTrailingUTF8(text[text.size() - end]))
    {
      --end;
    }
    _start.Offset = start;
    _oldEnd = {before, oldText.size() - end};
    _end = {before, text.size() - end};
  }

  auto EditedLines::InOldText(Position position) const noexcept -> Position
  {
    return position.Box == _end.Box ? Position {_oldEnd.Box, position.Offset - _end.Offset + _oldEnd.Offset}
                                    : Position {position.Box - _end.Box + _oldEnd.Box, position.Offset};
  }

  auto EditedLines::InText(Position position) const noexcept -> Position
  {
    return position.Box == _oldEnd.Box ? Position {_end.Box, position.Offset - _oldEnd.Offset + _end.Offset}
                                       : Position {position.Box - _oldEnd.Box + _end.Box, position.Offset};
  }

  Maybe<InlineLayoutResult> EditedLines::LayOut(const LayOutLines &layOut) noexcept
  {
    const auto &oldLines = _oldFragment->Lines;
    auto lines =
      InlineLinesToLayOut {.First = _boxes.front(), .LinesBefore = _linesBefore, .Top = _contentTop};
    if (_linesBefore)
    {
      const auto start = *_oldStarts[_linesBefore];
      if (start.Box >= _boxes.size())
      {
        return null;
      }
      lines.First = _boxes[start.Box];
      lines.Offset = start.Offset;
      lines.Top = oldLines[_linesBefore - 1].LogicalBottom;
    }
    HashMap<const Box *, size_t> indexes;
    for (size_t index = 0; index < _boxes.size(); ++index)
    {
      indexes.insert_or_assign(_boxes[index], index);
    }
    lines.IsKnownFrom = [&](const Box &box, size_t offset, float top)
    {
      const auto position = Position {indexes.find(&box)->second, offset};
      if (position < _end)
      {
        return false;
      }
      const auto old = InOldText(position);
      for (auto index = _linesBefore + 1; index < oldLines.size(); ++index)
      {
        if (_oldStarts[index] != old)
        {
          continue;
        }
        // Moving them by less than a layout unit wouldn't round them as laying them out does.
        const auto moved = top - oldLines[index - 1].LogicalBottom;
        _moved = LayoutUnit(moved);
        if (_moved.ToFloat() != moved)
        {
          return false;
        }
        _firstAfter = index;
        return true;
      }
      return false;
    };
    // It mostly takes a few lines, so it's only given as much of the text at first.
    size_t firstAfterChange = _linesBefore + 1;
    while (firstAfterChange < oldLines.size()
           && !(_oldStarts[firstAfterChange] && *_oldStarts[firstAfterChange] >= _oldEnd))
    {
      ++firstAfterChange;
    }
    for (size_t more = 6;; more *= 8)
    {
      const auto last = firstAfterChange + more;
      const auto isAll = last >= oldLines.size() || !_oldStarts[last];
      lines.End = nullptr;
      if (!isAll)
      {
        const auto end = InText(*_oldStarts[last]);
        lines.End = _boxes[end.Box];
        lines.EndOffset = end.Offset;
      }
      auto hasReachedKnownLines = false;
      auto result = layOut(lines, hasReachedKnownLines);
      if (!result || hasReachedKnownLines || isAll)
      {
        return result;
      }
    }
  }

  void EditedLines::AddLinesBefore(BoxFragment &fragment) const noexcept
  {
    for (const auto &line : Span(_oldFragment->Lines).first(_linesBefore))
    {
      auto &kept = fragment.Lines.emplace_back(line);
      for (auto &item : kept.Items)
      {
        const auto index = std::ranges::find(_oldBoxes, item.GeneratingBox.get()) - _oldBoxes.begin();
        item.GeneratingBox = ShareCheckedPtr(_boxes[static_cast<size_t>(index)]);
      }
    }
  }

  void EditedLines::AddLinesAfter(BoxFragment &fragment) const noexcept
  {
    if (_firstAfter)
    {
      for (const auto &line : Span(_oldFragment->Lines).subspan(*_firstAfter))
      {
        auto &kept = fragment.Lines.emplace_back(line);
        for (auto &item : kept.Items)
        {
          const auto index = std::ranges::find(_oldBoxes, item.GeneratingBox.get()) - _oldBoxes.begin();
          const auto old = Position {static_cast<size_t>(index), item.TextStart};
          const auto position = InText(old);
          item.GeneratingBox = ShareCheckedPtr(_boxes[position.Box]);
          if (item.GeneratingBox->IsInlineTextBox())
          {
            item.MoveInText(static_cast<ptrdiff_t>(position.Offset) - static_cast<ptrdiff_t>(old.Offset));
          }
        }
        if (_moved)
        {
          kept.MoveBy({0_lu, _moved});
          kept.PaintedBounds = null;
          kept.LogicalBottom += _moved.ToFloat();
          kept.Baseline = kept.Baseline ? Maybe<LayoutUnit>(*kept.Baseline + _moved) : null;
        }
      }
    }
    InlineFragment *previous = nullptr;
    for (auto &line : fragment.Lines)
    {
      for (auto &item : line.Items)
      {
        item.IsFirstForBox = !previous || previous->GeneratingBox != item.GeneratingBox;
        item.IsLastForBox = true;
        if (!item.IsFirstForBox)
        {
          previous->IsLastForBox = false;
        }
        previous = &item;
      }
    }
  }
}
