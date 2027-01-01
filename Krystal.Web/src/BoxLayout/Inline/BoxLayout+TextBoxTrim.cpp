#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  bool BoxLayout::IsLaidOutAsBlock(const Box &box) noexcept
  {
    const auto &parent = box.Parent();
    return box.IsBlockContainer() && box.IsBlockLevelBox() && box.IsInFlow() && parent.IsBlockContainer()
           && !parent.IsFlexBox() && !parent.IsGridFormattingContext();
  }

  bool BoxLayout::EndsFormattedLines(const Box &box) noexcept
  {
    return box.IsBlockLevelBox() && box.IsInFlow() && !box.IsListMarkerBox() && !IsLaidOutAsBlock(box)
           && box.Parent().IsBlockContainer() && !box.Parent().IsFlexBox()
           && !box.Parent().IsGridFormattingContext();
  }

  bool BoxLayout::StartsWithSpanner(const ElementBox &box) const noexcept
  {
    const auto *first = box.FirstChild() ? DynamicDowncast<ElementBox>(*box.FirstChild()) : nullptr;
    return IsBlockLayoutMulticol(box) && first && SpannedMulticol(*first) == &box;
  }

  bool BoxLayout::IsPassedForFormattedLines(const BoxFragment &fragment) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    if (box.EstablishesBlockFormattingContext() && !IsLaidOutAsBlock(box))
    {
      return true;
    }
    return box.IsAnonymous()
           && (fragment.Lines.empty()
               || (!HasLeafItem(fragment.Lines.front()) && !fragment.Lines.front().HeldBlock));
  }

  bool BoxLayout::HasLeafItem(const LineFragment &line) noexcept
  {
    return std::ranges::any_of(line.Items,
                               [](const InlineFragment &item)
                               {
                                 const auto &box = *item.GeneratingBox;
                                 return Is<InlineTextBox>(box) || box.IsAtomicInlineBox()
                                        || box.IsLineBreakBox();
                               });
  }

  bool BoxLayout::HasContentfulLine(const BoxFragment &fragment) noexcept
  {
    return std::ranges::any_of(fragment.Lines,
                               [](const LineFragment &line) { return HasLeafItem(line) || line.HeldBlock; });
  }

  bool BoxLayout::HoldsFormattedLines(const BoxFragment &fragment) const noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    return box.IsBlockContainer() && !box.IsListMarkerBox()
           && (!box.EstablishesBlockFormattingContext() || IsLaidOutAsBlock(box)
               || fragment.RareData().IsColumnSpanner)
           && !box.Parent().IsInlineBox()
           && box.Style().GetPseudoElementType() != css::PseudoElementType::FirstLetter;
  }

  const BoxFragment *BoxLayout::LastFormattedLineRoot(const BoxFragment &fragment) const noexcept
  {
    if (HasContentfulLine(fragment))
    {
      for (auto line = fragment.Lines.rbegin(); line != fragment.Lines.rend(); ++line)
      {
        if (!line->HeldBlock)
        {
          if (!HasLeafItem(*line))
          {
            continue;
          }
          break;
        }
        for (auto child = fragment.Children.rbegin(); child != fragment.Children.rend(); ++child)
        {
          const auto &childBox = *child->GeneratingBox;
          if (childBox.IsBlockLevelBox() && childBox.IsInFlow() && childBox.IsBlockContainer())
          {
            if (const auto *root = LastFormattedLineRoot(*child))
            {
              return root;
            }
            if (std::ranges::any_of(child->Lines, HasLeafItem))
            {
              return &*child;
            }
            break;
          }
        }
        break;
      }
    }
    for (auto child = fragment.Children.rbegin(); child != fragment.Children.rend(); ++child)
    {
      if (!HoldsFormattedLines(*child))
      {
        if (EndsFormattedLines(*child->GeneratingBox))
        {
          return nullptr;
        }
        continue;
      }
      if (child->BorderBoxRect.Height() > child->ContentBoxRect.MaxY())
      {
        return nullptr;
      }
      if (HasContentfulLine(*child))
      {
        const auto *root = LastFormattedLineRoot(*child);
        return root ? root : &*child;
      }
      if (const auto *root = LastFormattedLineRoot(*child))
      {
        return root;
      }
      if (!IsPassedForFormattedLines(*child))
      {
        return nullptr;
      }
    }
    return nullptr;
  }

  BoxLayout::BlockLayoutTextBoxTrimScope
    BoxLayout::EnterTextBoxTrim(const ElementBox &box, LayoutUnit borderAndPaddingBefore) noexcept
  {
    auto trim = box.Style().TextBoxTrim();
    // What's in a multi-column container's columns, or spans them, is trimmed with what's around it.
    auto isMulticol = IsBlockLayoutMulticol(box);

    auto startsWithSpanner = StartsWithSpanner(box);
    if (trim == css::computed::TextBoxTrim::None)
    {
      if (isMulticol && _textBoxTrim)
      {
        auto scope = BlockLayoutTextBoxTrimScope {_textBoxTrim, true};
        _textBoxTrim = BlockLayoutTextBoxTrim {_textBoxTrim->TrimsFirstFormattedLine && !startsWithSpanner,
                                               _textBoxTrim->LastFormattedLineRoot};
        return scope;
      }
      if (box.EstablishesBlockFormattingContext() && !IsLaidOutAsBlock(box) && !SpannedMulticol(box))
      {
        return {std::exchange(_textBoxTrim, null), true};
      }
      if (_textBoxTrim && _textBoxTrim->TrimsFirstFormattedLine && borderAndPaddingBefore)
      {
        _textBoxTrim->TrimsFirstFormattedLine = false;
      }
      return {};
    }
    auto scope = BlockLayoutTextBoxTrimScope {_textBoxTrim, true};
    auto trimsFirst = trim == css::computed::TextBoxTrim::TrimStart
                      || trim == css::computed::TextBoxTrim::TrimBoth
                      || (_textBoxTrim && _textBoxTrim->TrimsFirstFormattedLine);
    const Box *lastRoot = nullptr;
    if (trim == css::computed::TextBoxTrim::TrimEnd || trim == css::computed::TextBoxTrim::TrimBoth)
    {
      if (auto it = _textBoxTrimEndRoots.find(&box); it != _textBoxTrimEndRoots.end())
      {
        lastRoot = it->second;
      }
      else if (HasInlineContent(box))
      {
        lastRoot = &box;
      }
      else if (isMulticol && !EndsWithAnySpanner(box))
      {
        // Balancing goes by how high its flow is with that trimmed.
        lastRoot = LastInlineRoot(box);
      }
    }
    if (!lastRoot && _textBoxTrim)
    {
      lastRoot = _textBoxTrim->LastFormattedLineRoot;
    }
    auto entered = BlockLayoutTextBoxTrim {trimsFirst && !startsWithSpanner, lastRoot};
    if (isMulticol)
    {
      if (trim != css::computed::TextBoxTrim::TrimEnd && !startsWithSpanner)
      {
        entered.StartsOfColumns = &box;
      }
      if (trim != css::computed::TextBoxTrim::TrimStart)
      {
        entered.EndsOfColumns = &box;
      }
    }
    else if (_textBoxTrim)
    {
      // What a box in the columns trims itself isn't trimmed in each of them.
      entered.StartsOfColumns =
        trim == css::computed::TextBoxTrim::TrimEnd ? _textBoxTrim->StartsOfColumns : nullptr;
      entered.EndsOfColumns =
        trim == css::computed::TextBoxTrim::TrimStart ? _textBoxTrim->EndsOfColumns : nullptr;
    }
    _textBoxTrim = entered;
    return scope;
  }

  bool BoxLayout::EndsWithSpanner(const ElementBox &box, const Box &spanner) noexcept
  {
    const auto *last = box.LastChild();
    while (last && !last->IsInFlow())
    {
      last = last->PreviousSibling();
    }
    if (last == &spanner)
    {
      return true;
    }
    const auto *element = last ? DynamicDowncast<ElementBox>(*last) : nullptr;
    return element && !element->EstablishesBlockFormattingContext() && EndsWithSpanner(*element, spanner);
  }

  bool BoxLayout::HasSpaceBelowContent(const ElementBox &box) const noexcept
  {
    // It may not have been laid out yet. Any width will do for telling whether there's some.
    auto edges = ResolveBlockLayoutBoxEdges(box, 100_lu);
    return edges.Border.Bottom + edges.Padding.Bottom > 0;
  }

  const ElementBox *BoxLayout::LastInlineRoot(const ElementBox &box) const noexcept
  {
    if (HasInlineContent(box))
    {
      return &box;
    }
    const auto *last = box.LastChild();
    while (last && !last->IsInFlow())
    {
      last = last->PreviousSibling();
    }
    const auto *element = last ? DynamicDowncast<ElementBox>(*last) : nullptr;
    return element && element->IsBlockContainer()
               && (!element->EstablishesBlockFormattingContext() || IsLaidOutAsBlock(*element))
               && !HasSpaceBelowContent(*element)
             ? LastInlineRoot(*element)
             : nullptr;
  }

  Maybe<BoxLayout::BlockLayoutTextBoxTrim> BoxLayout::SpannerTextBoxTrim(const ElementBox &box,
                                                                         const ElementBox &spanner,
                                                                         bool isFirst) const noexcept
  {
    auto trim = box.Style().TextBoxTrim();
    auto result = BlockLayoutTextBoxTrim {};
    if (_textBoxTrim)
    {
      result.TrimsFirstFormattedLine = _textBoxTrim->TrimsFirstFormattedLine && isFirst;
      result.LastFormattedLineRoot = _textBoxTrim->LastFormattedLineRoot;
    }
    if (isFirst
        && (trim == css::computed::TextBoxTrim::TrimStart || trim == css::computed::TextBoxTrim::TrimBoth))
    {
      result.TrimsFirstFormattedLine = true;
    }

    if ((trim == css::computed::TextBoxTrim::TrimEnd || trim == css::computed::TextBoxTrim::TrimBoth)
        && EndsWithSpanner(box, spanner))
    {
      result.LastFormattedLineRoot = LastInlineRoot(spanner);
    }
    if (!result.TrimsFirstFormattedLine && !result.LastFormattedLineRoot)
    {
      return null;
    }
    return result;
  }

  void BoxLayout::LeaveTextBoxTrim(const BlockLayoutTextBoxTrimScope &scope,
                                   const BoxFragment &fragment) noexcept
  {
    if (scope.Restores)
    {
      _textBoxTrim = scope.Previous;
    }
    // A spanner that starts it is yet to be laid out.
    if (_textBoxTrim && _textBoxTrim->TrimsFirstFormattedLine && !IsPassedForFormattedLines(fragment)
        && !StartsWithSpanner(Downcast<ElementBox>(*fragment.GeneratingBox)))
    {
      _textBoxTrim->TrimsFirstFormattedLine = false;
    }
  }

  bool BoxLayout::SkipsLineClamp(const ElementBox &box) const noexcept
  {
    const auto &style = box.Style();
    auto display = style.Display();
    auto isBlockScrollContainer = css::computed::IsBlockType(display)
                                  && css::computed::GeneratesBlockContainer(display)
                                  && style.OverflowX() != css::computed::Overflow::Visible
                                  && style.OverflowX() != css::computed::Overflow::Clip;
    const auto *element = _tree.GeneratingElement(box);
    return box.IsFloatingPositioned() || isBlockScrollContainer
           || css::used::Contain(style).Contains(css::computed::ContainValue::Layout)
           || style.ContainerType() != css::computed::ContainerType::Normal
           || (element && css::used::ShouldApplyPaintContainment(style, *element))
           || (box.IsGridItem() && !style.GridTemplateColumns().Subgrid && !style.GridTemplateRows().Subgrid);
  }

  BoxLayout::BlockLayoutLineClampScope BoxLayout::EnterLineClamp(const ElementBox &box) noexcept
  {
    auto scope = BlockLayoutLineClampScope {_lineClamp};
    const auto &style = box.Style();
    auto discards = style.OverflowContinue() == css::computed::OverflowContinue::Discard;
    if (auto maxLines = style.MaxLines().TryValue())
    {
      _lineClamp = BlockLayoutState::LineClamp {static_cast<size_t>(maxLines->Value), discards};
      scope.StartsLineClamp = true;
    }
    else if (_lineClamp && SkipsLineClamp(box))
    {
      _lineClamp = null;
      scope.SkipsLineCounting = true;
    }
    else if (_lineClamp)
    {
      _lineClamp->ShouldDiscardOverflow |= discards;
    }
    return scope;
  }

  void BoxLayout::LeaveLineClamp(const BlockLayoutLineClampScope &scope, size_t lineCount) noexcept
  {
    auto inner = std::exchange(_lineClamp, scope.Previous);
    if (!_lineClamp || scope.SkipsLineCounting)
    {
      return;
    }
    auto remaining = scope.StartsLineClamp || !inner ? _lineClamp->MaximumLines : inner->MaximumLines;
    _lineClamp->MaximumLines = remaining - std::min(remaining, lineCount);
  }
}
