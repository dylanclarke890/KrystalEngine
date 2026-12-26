#include "Krystal.Web/Painting/Placement/CaretPlacement.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/Inline/CaretWidth.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Text/Computed/WhiteSpaceCollapse.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/LinePainting.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace krys::web::painting
{
  namespace
  {
    /// @brief The line of its block container that @p item is on.
    KRYS_NODISCARD const layout::LineFragment *LineOf(const layout::BoxFragment &container,
                                                      const layout::InlineFragment &item) noexcept
    {
      auto it = std::ranges::find_if(
        container.Lines, [&](const layout::LineFragment &line)
        { return std::ranges::any_of(line.Items, [&](const auto &other) { return &other == &item; }); });
      return it == container.Lines.end() ? nullptr : &*it;
    }

    /// @brief Which end of a line its text is aligned to, physically: its left, or in vertical text its top,
    /// or its right or bottom.
    enum class CaretAlignment : uint8
    {
      Left,
      Centre,
      Right,
    };

    KRYS_NODISCARD CaretAlignment CaretAlignmentIn(const css::ComputedStyle &style) noexcept
    {
      auto writingMode = style.GetWritingMode();
      auto leftIf = [](bool isLeft)
      {
        return isLeft ? CaretAlignment::Left : CaretAlignment::Right;
      };
      switch (style.TextAlign())
      {
        case css::computed::TextAlign::Left:
        case css::computed::TextAlign::WebKitLeft:   return leftIf(writingMode.IsLogicalLeftLineLeft());
        case css::computed::TextAlign::Right:
        case css::computed::TextAlign::WebKitRight:  return leftIf(!writingMode.IsLogicalLeftLineLeft());
        case css::computed::TextAlign::Center:
        case css::computed::TextAlign::WebKitCenter: return CaretAlignment::Centre;
        case css::computed::TextAlign::End:          return leftIf(!writingMode.IsLogicalLeftInlineStart());
        default:                                     return leftIf(writingMode.IsLogicalLeftInlineStart());
      }
    }

    /// @brief @p rect, along and across the lines of a box as large as @p size in @p writingMode, from its
    /// top left.
    KRYS_NODISCARD RectF InBox(const LayoutRect &rect, WritingMode writingMode, LayoutSize size) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return RectF(rect);
      }
      auto x = writingMode.IsBlockFlipped() ? size.Width() - rect.MaxY() : rect.Y();
      return RectF(LayoutRect(x, rect.X(), rect.Height(), rect.Width()));
    }

    /// @brief The caret at @p position along @p line of @p container, as high as the line's selection, from
    /// the container's border box's top left. It keeps to the line and the container.
    KRYS_NODISCARD RectF CaretOnLine(const layout::BoxFragment &container, const layout::LineFragment &line,
                                     float position) noexcept
    {
      const auto &style = container.GeneratingBox->Style();
      auto writingMode = style.GetWritingMode();
      auto isHorizontal = writingMode.IsHorizontal();
      auto size = container.BorderBoxRect.Size();
      auto [top, bottom] = FragmentLineHighlightExtent(container, line);
      if (!isHorizontal && writingMode.IsBlockFlipped())
      {
        auto flippedTop = size.Width() - bottom;
        bottom = size.Width() - top;
        top = flippedTop;
      }
      const auto &content = line.RootInlineBoxRect;
      auto lineLeft = (isHorizontal ? content.X() : content.Y()).ToFloat();
      auto lineRight = (isHorizontal ? content.MaxX() : content.MaxY()).ToFloat();
      for (const auto &item : line.Items)
      {
        // Before layout units round it.
        lineRight = std::max(lineRight, item.LineRight);
      }
      auto containerLeft = 0.f;
      auto containerRight = (isHorizontal ? size.Width() : size.Height()).ToFloat();
      if (container.ColumnWidth > 0_lu)
      {
        // It keeps to its column.
        const auto &column = line.LineBoxRect;
        containerLeft = (isHorizontal ? column.X() : column.Y()).ToFloat();
        containerRight = (isHorizontal ? column.MaxX() : column.MaxY()).ToFloat();
      }
      // Its width is on both sides of the position.
      constexpr auto before = CaretWidth() / 2;
      constexpr auto after = CaretWidth() - before;
      auto left = std::round(position - static_cast<float>(before));
      if (CaretAlignmentIn(style) == CaretAlignment::Right)
      {
        left = std::max(left, std::min(containerLeft, lineLeft));
        left = std::min(left, lineRight - static_cast<float>(CaretWidth()));
      }
      else
      {
        left = std::min(left, std::max(containerRight, lineRight) - static_cast<float>(after));
        left = std::max(left, lineLeft);
      }
      return InBox(LayoutRect(static_cast<int32>(left), top.ToInt(), CaretWidth(), (bottom - top).ToInt()),
                   writingMode, size);
    }

    /// @brief @p rect, from the top left of the border box of the block container that @p placed, on a line,
    /// is in, in the space it's in.
    KRYS_NODISCARD PlacedCaret InSpaceOf(const PlacedFragment &placed, RectF rect) noexcept
    {
      const auto &item = *placed.Item;
      auto location = item.GeneratingBox->IsInlineTextBox() ? PointF(item.TextLeft, item.TextTop)
                                                            : PointF(item.Rect.Location());
      auto inContainer = rect;
      rect.MoveBy(placed.Rect.Location() - ToSizeF(location));
      return {&placed, rect, placed.Fragment, inContainer};
    }

    /// @brief The caret at @p offset, into its node's text, in the text fragment @p placed.
    KRYS_NODISCARD Maybe<PlacedCaret> CaretInText(const layout::BoxTree &tree, const PlacedFragment &placed,
                                                  uint64 offset) noexcept
    {
      const auto &item = *placed.Item;
      const auto *line = LineOf(*placed.Fragment, item);
      if (!line)
      {
        return null;
      }
      auto writingMode = item.Style().GetWritingMode();
      auto rect = RectF(PointF(item.TextLeft, item.TextTop), SizeF(item.Rect.Size()));
      auto length = static_cast<uint32>(item.Run().Length());
      // It keeps to what `text-overflow` leaves of it.
      auto shown = static_cast<uint32>(std::min<size_t>(length, item.VisibleTextLength.value_or(length)));
      auto start = item.VisibleTextIsAtEnd ? length - shown : 0u;
      auto at = FragmentTextOffset(tree, item, offset, length, start, start + shown);
      auto isLtr = item.Run().Ltr();
      auto part = rect;
      if (Downcast<layout::InlineTextBox>(*item.GeneratingBox).IsCombined())
      {
        // It's one glyph, which carets are only before or after.
        if (at == start)
        {
          part.SetHeight(0);
        }
      }
      else
      {
        part = isLtr ? FragmentTextPartRect(item, rect, 0, at) : FragmentTextPartRect(item, rect, at, length);
      }
      auto edge = writingMode.IsHorizontal()     ? part.MaxX()
                  : writingMode.IsLineOverLeft() ? part.Y()
                                                 : part.MaxY();
      return InSpaceOf(placed, CaretOnLine(*placed.Fragment, *line, edge));
    }

    /// @brief The first of what's on the line after that of @p placed, the last on its own, if it's text that
    /// follows it without a break.
    KRYS_NODISCARD const layout::InlineFragment *WrappedTextAfter(const PlacedFragment &placed) noexcept
    {
      const auto *line = LineOf(*placed.Fragment, *placed.Item);
      if (!line)
      {
        return nullptr;
      }
      auto isInlineBox = [](const layout::InlineFragment &item)
      {
        return item.GeneratingBox->IsInlineBox() && !item.GeneratingBox->IsInlineTextBox()
               && !item.GeneratingBox->IsLineBreakBox();
      };
      for (const auto *item = placed.Item + 1; item != line->Items.data() + line->Items.size(); ++item)
      {
        if (!isInlineBox(*item))
        {
          return nullptr;
        }
      }
      auto next = line + 1;
      if (next == placed.Fragment->Lines.data() + placed.Fragment->Lines.size())
      {
        return nullptr;
      }
      auto first = std::ranges::find_if_not(next->Items, isInlineBox);
      return first != next->Items.end() && first->GeneratingBox->IsInlineTextBox() ? &*first : nullptr;
    }

    /// @brief The caret at @p offset into @p text, which none of its @p fragments show: on a line with only a
    /// line break kept in the text on it, as many lines from one they're on as there are breaks between.
    KRYS_NODISCARD Maybe<PlacedCaret> CaretOnBlankLine(const layout::BoxTree &tree, const Text &text,
                                                       Span<const PlacedFragment> fragments,
                                                       uint64 offset) noexcept
    {
      const PlacedFragment *before = nullptr;
      const PlacedFragment *after = nullptr;
      auto startOf = [&](const PlacedFragment &placed)
      {
        return tree.TextOffset(*placed.Item->GeneratingBox) + placed.Item->TextStart;
      };
      auto endOf = [&](const PlacedFragment &placed)
      {
        return tree.TextOffset(*placed.Item->GeneratingBox) + placed.Item->TextEnd;
      };
      for (const auto &placed : fragments)
      {
        if (endOf(placed) < offset && (!before || endOf(placed) > endOf(*before)))
        {
          before = &placed;
        }
        if (startOf(placed) > offset && (!after || startOf(placed) < startOf(*after)))
        {
          after = &placed;
        }
      }
      const auto *nearest = before ? before : after;
      if (!nearest
          || nearest->Item->Style().WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::Collapse)
      {
        return null;
      }
      auto data = utf8_stringview(text.Data());
      auto from = before ? endOf(*before) : offset;
      auto to = before ? offset : startOf(*after);
      auto breaks = std::ranges::count(data.substr(from, to - from), u8'\n');
      const auto &lines = nearest->Fragment->Lines;
      const auto *line = LineOf(*nearest->Fragment, *nearest->Item);
      auto index = (line ? line - lines.data() : 0) + (before ? breaks : -breaks);
      if (!line || !breaks || index < 0 || index >= std::ssize(lines))
      {
        return null;
      }
      const auto &blank = lines[static_cast<size_t>(index)];
      auto writingMode = nearest->Item->Style().GetWritingMode();
      const auto &content = blank.RootInlineBoxRect;
      auto startsLeft = writingMode.IsLogicalLeftInlineStart();
      auto edge = writingMode.IsHorizontal() ? (startsLeft ? content.X() : content.MaxX())
                                             : (startsLeft ? content.Y() : content.MaxY());
      return InSpaceOf(*nearest, CaretOnLine(*nearest->Fragment, blank, edge.ToFloat()));
    }

    /// @brief The caret at @p offset into @p text, in SVG text: before the character there, or after the
    /// last.
    KRYS_NODISCARD Maybe<PlacedCaret> CaretInSVGText(const FragmentPlacement &placement, const Text &text,
                                                     uint64 offset) noexcept
    {
      const auto *element = text.ParentElement();
      auto fragments = element ? placement.FragmentsOf(*element) : Span<const PlacedFragment> {};
      const auto *svg = fragments.empty() ? nullptr : fragments.front().SVG;
      const auto *svgText = svg ? svg->TextPart.Text : nullptr;
      if (!svgText)
      {
        return null;
      }
      const auto &tree = placement.Tree();
      auto caret = Maybe<PlacedCaret> {};
      for (auto index = svg->TextPart.FirstRun; index < svg->TextPart.EndRun; ++index)
      {
        const auto &run = svgText->Runs[index];
        const auto &item = svgText->FragmentOf(run);
        if (FragmentTextNode(tree, *item.GeneratingBox) != &text)
        {
          continue;
        }
        auto runStart = tree.TextOffset(*item.GeneratingBox) + item.TextStart;
        auto isRtl = item.Direction == text::TextDirection::RTL;
        for (const auto &character : run.Characters)
        {
          auto start = runStart + character.Start;
          auto end = runStart + character.End;
          if (character.IsEllipsis || character.IsHidden || offset < start || offset > end)
          {
            continue;
          }
          auto isAfter = offset == end;
          auto cell = svgText->CellOf(run, character);
          caret = PlacedCaret {.Placed = &fragments.front(),
                               .Rect = RectF(std::round(isAfter != isRtl ? cell.MaxX() : cell.X()), cell.Y(),
                                             static_cast<float>(CaretWidth()), cell.Height()),
                               .SVGText = svgText};
          if (!isAfter)
          {
            return caret;
          }
        }
      }
      return caret;
    }

    KRYS_NODISCARD Maybe<PlacedCaret> CaretInTextNode(const FragmentPlacement &placement, const Text &text,
                                                      uint64 offset, Affinity affinity) noexcept
    {
      const auto &tree = placement.Tree();
      auto fragments = placement.FragmentsOf(text);
      const PlacedFragment *chosen = nullptr;
      const layout::LineFragment *chosenLine = nullptr;
      for (const auto &placed : fragments)
      {
        const auto &item = *placed.Item;
        auto boxStart = tree.TextOffset(*item.GeneratingBox);
        auto start = boxStart + item.TextStart;
        auto end = boxStart + item.TextEnd;
        if (offset < start || offset > end)
        {
          continue;
        }
        if (offset > start && offset < end)
        {
          return CaretInText(tree, placed, offset);
        }
        // Where two meet on a line it's in the leftmost, whichever way they run, and where lines do, its
        // affinity says which it's on.
        const auto *line = LineOf(*placed.Fragment, item);
        if (chosen && line == chosenLine)
        {
          continue;
        }
        chosen = &placed;
        chosenLine = line;
        if (affinity == (offset == start ? Affinity::Downstream : Affinity::Upstream))
        {
          return CaretInText(tree, placed, offset);
        }
      }
      if (fragments.empty())
      {
        return CaretInSVGText(placement, text, offset);
      }
      if (!chosen)
      {
        return CaretOnBlankLine(tree, text, fragments, offset);
      }
      if (affinity == Affinity::Downstream && chosen == &fragments.back())
      {
        // What it wraps before may be in another element.
        if (const auto *next = WrappedTextAfter(*chosen))
        {
          if (const auto *nextNode = FragmentTextNode(tree, *next->GeneratingBox))
          {
            auto nextFragments = placement.FragmentsOf(*nextNode);
            auto placed = std::ranges::find(nextFragments, next, &PlacedFragment::Item);
            if (placed != nextFragments.end())
            {
              return CaretInText(tree, *placed, tree.TextOffset(*next->GeneratingBox) + next->TextStart);
            }
          }
        }
      }
      return CaretInText(tree, *chosen, offset);
    }

    /// @brief The caret in a box with nothing in it, as large as @p size, whose content starts @p insets in
    /// from its border box, and whose first line starts @p indent in: where its text would start, as high as
    /// its font. It's from the border box's top left.
    KRYS_NODISCARD RectF CaretInEmptyBox(const css::ComputedStyle &style, LayoutSize size,
                                         const RectEdges<LayoutUnit> &insets, LayoutUnit indent) noexcept
    {
      auto writingMode = style.GetWritingMode();
      auto isHorizontal = writingMode.IsHorizontal();
      auto length = isHorizontal ? size.Width() : size.Height();
      auto left = isHorizontal ? insets.Left() : insets.Top();
      auto right = length - (isHorizontal ? insets.Right() : insets.Bottom());
      auto startsLeft = writingMode.IsLogicalLeftInlineStart();
      auto x = left;
      switch (CaretAlignmentIn(style))
      {
        case CaretAlignment::Left:   x += startsLeft ? indent : 0_lu; break;
        case CaretAlignment::Centre: x = (left + right + (startsLeft ? indent : -indent)) / 2; break;
        case CaretAlignment::Right:  x = right - CaretWidth() - (startsLeft ? 0_lu : indent); break;
      }
      x = std::min(x, std::max(right - CaretWidth(), 0_lu));
      auto lineHeight = LayoutUnit::FromFloatCeil(style.ComputedLineHeight());
      auto height = std::min(lineHeight, LayoutUnit(style.MetricsOfPrimaryFont().Height()));
      auto before = isHorizontal                   ? insets.Top()
                    : writingMode.IsBlockFlipped() ? insets.Right()
                                                   : insets.Left();
      return InBox(
        LayoutRect(x, before + std::max(0_lu, (lineHeight - height) / 2), LayoutUnit(CaretWidth()), height),
        writingMode, size);
    }

    /// @brief Whether anything in @p box is a node's.
    KRYS_NODISCARD bool HoldsNodes(const layout::BoxTree &tree, const layout::Box &box) noexcept
    {
      const auto *element = DynamicDowncast<layout::ElementBox>(box);
      for (const auto *child = element ? element->FirstChild() : nullptr; child; child = child->NextSibling())
      {
        if (tree.GeneratingNode(*child) || HoldsNodes(tree, *child))
        {
          return true;
        }
      }
      return false;
    }

    /// @brief The caret at @p rect from the top left of the box @p placed's border box.
    KRYS_NODISCARD PlacedCaret FromBoxCorner(const PlacedFragment &placed, const RectF &rect) noexcept
    {
      auto caret = PlacedCaret {&placed, rect, placed.Fragment, rect};
      caret.Rect.MoveBy(placed.Rect.Location());
      // It's painted over a box that paints no carets of its own.
      if (placed.Parent && placed.Fragment->GeneratingBox->IsReplacedBox())
      {
        caret.Container = placed.Parent;
        caret.RectInContainer.MoveBy(PointF(placed.Fragment->BorderBoxRect.Location()));
      }
      return caret;
    }

    /// @brief The caret before the box @p placed, or after it if @p isAfter: at that edge of it, as high as
    /// the line it's on or as it is, but at least as its font is.
    KRYS_NODISCARD PlacedCaret CaretBesideBox(const PlacedFragment &placed, const Node &node,
                                              bool isAfter) noexcept
    {
      const auto &fragment = *placed.Fragment;
      const auto &box = *fragment.GeneratingBox;
      const auto &style = box.Style();
      const layout::LineFragment *line = nullptr;
      if (placed.Parent && box.IsAtomicInlineBox())
      {
        auto it =
          std::ranges::find_if(placed.Parent->Lines,
                               [&](const layout::LineFragment &other)
                               {
                                 return std::ranges::any_of(other.Items, [&](const auto &item)
                                                            { return item.GeneratingBox.get() == &box; });
                               });
        line = it != placed.Parent->Lines.end() ? &*it : nullptr;
      }
      // Along the lines it's on.
      auto writingMode =
        line ? placed.Parent->GeneratingBox->Style().GetWritingMode() : style.GetWritingMode();
      auto isHorizontal = writingMode.IsHorizontal();
      auto size = fragment.BorderBoxRect.Size();
      auto rect = LayoutRect(
        LayoutPoint {}, LayoutSize(LayoutUnit(CaretWidth()), isHorizontal ? size.Height() : size.Width()));
      if (isAfter != writingMode.IsInlineFlipped())
      {
        rect.SetX((isHorizontal ? size.Width() : size.Height()) - CaretWidth());
      }
      if (line)
      {
        // From the box, along the block axis.
        auto top = isHorizontal                   ? line->ContentTop - fragment.BorderBoxRect.Y()
                   : writingMode.IsBlockFlipped() ? fragment.BorderBoxRect.MaxX() - line->ContentBottom
                                                  : line->ContentTop - fragment.BorderBoxRect.X();
        rect.SetY(top);
        rect.SetHeight(line->ContentBottom - line->ContentTop);
      }
      auto fontHeight = LayoutUnit(style.MetricsOfPrimaryFont().Height());
      if (fontHeight > rect.Height()
          || !(box.IsReplacedBox() || box.IsAtomicInlineBox() || IsRenderedTable(&node)))
      {
        rect.SetHeight(fontHeight);
      }
      auto inBox = InBox(rect, writingMode, size);
      if (!EditingIgnoresContent(node) && !IsRenderedTable(&node))
      {
        // It's in the box.
        auto border = FragmentBorderWidths(style);
        auto padding = FragmentPadding(fragment, border);
        inBox.Move((border.Left() + padding.Left()).ToFloat(), (border.Top() + padding.Top()).ToFloat());
      }
      return FromBoxCorner(placed, inBox);
    }
  }

  Maybe<PlacedCaret> CaretAt(const FragmentPlacement &placement, const Position &position,
                             Affinity affinity) noexcept
  {
    const auto *node = position.DeprecatedNode();
    if (!node)
    {
      return null;
    }
    auto offset = static_cast<uint64>(std::max(0, position.DeprecatedEditingOffset()));
    if (const auto *text = DynamicDowncast<Text>(*node))
    {
      return CaretInTextNode(placement, *text, offset, affinity);
    }
    auto fragments = placement.FragmentsOf(*node);
    if (fragments.empty() || fragments.front().SVG || fragments.front().Column)
    {
      return null;
    }
    const auto &tree = placement.Tree();
    const auto &first = fragments.front();
    const auto &box = first.GeneratingBox();
    if (first.Item && box.IsLineBreakBox())
    {
      const auto *line =
        offset || box.IsWordBreakOpportunity() ? nullptr : LineOf(*first.Fragment, *first.Item);
      if (!line)
      {
        return null;
      }
      auto writingMode = box.Style().GetWritingMode();
      const auto &content = line->RootInlineBoxRect;
      auto startsLeft = writingMode.IsLogicalLeftLineLeft();
      auto edge = writingMode.IsHorizontal() ? (startsLeft ? content.X() : content.MaxX())
                                             : (startsLeft ? content.Y() : content.MaxY());
      return InSpaceOf(first, CaretOnLine(*first.Fragment, *line, edge.ToFloat()));
    }
    if (first.Item)
    {
      if (HoldsNodes(tree, box))
      {
        return null;
      }
      const auto &style = first.Item->Style();
      auto insets = FragmentBorderWidths(style);
      insets += InlineBoxPadding(style, *first.Fragment);
      auto rect = CaretInEmptyBox(style, first.Item->Rect.Size(), insets, 0_lu);
      rect.MoveBy(PointF(first.Item->Rect.Location()));
      return InSpaceOf(first, rect);
    }
    if (!box.IsReplacedBox() && !layout::MenuListOf(tree.GeneratingElement(box)) && !IsRenderedTable(node)
        && !HoldsNodes(tree, box))
    {
      const auto &fragment = *first.Fragment;
      const auto &style = box.FirstLineStyle();
      auto insets = FragmentBorderWidths(box.Style());
      insets += FragmentPadding(fragment, FragmentBorderWidths(box.Style()));
      const auto &content = fragment.ContentBoxRect;
      auto indent = css::ToUsed<LayoutUnit>(
        style.TextIndent().Length, style.GetWritingMode().IsHorizontal() ? content.Width() : content.Height(),
        style.UsedZoomForLength());
      auto rect = CaretInEmptyBox(style, fragment.BorderBoxRect.Size(), insets, indent);
      return FromBoxCorner(first, rect);
    }
    if (first.Fragment->ContentBoxRect.Height() > 0 && CanHaveChildrenForEditing(*node)
        && HoldsNodes(tree, box) && !IsRenderedTable(node))
    {
      // It's beside something in it, or around it.
      for (const auto &equivalent :
           {position.Downstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary),
            position.Upstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary)})
      {
        if (equivalent.DeprecatedNode() != node)
        {
          return CaretAt(placement, equivalent, Affinity::Upstream);
        }
      }
    }
    return CaretBesideBox(offset ? fragments.back() : first, *node, offset > 0);
  }

  bool IsCaretFixed(const PlacedCaret &caret) noexcept
  {
    for (const auto *box = &caret.Placed->GeneratingBox(); !Is<layout::InitialContainingBlock>(*box);
         box = &box->Parent())
    {
      if (box->IsFixedPositioned())
      {
        return Is<layout::InitialContainingBlock>(box->OutOfFlowContainingBlock());
      }
    }
    return false;
  }
}
