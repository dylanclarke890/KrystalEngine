#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Text/TextBreakIterator.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextQueries.hpp"
#include "Krystal.Web/CSS/Text/Computed/WhiteSpaceCollapse.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLogicalOrderTraversal.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorTextBox.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/UsedValues.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListItem.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListMarker.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderFlexibleBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderLineBreak.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderTextFragment.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTable.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableRow.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief The box @p node is rendered as in @p placement.
    KRYS_NODISCARD const layout::Box *BoxOf(const painting::FragmentPlacement &placement,
                                            const Node &node) noexcept
    {
      return placement.Tree().BoxOf(node);
    }

    /// @brief Whether any of @p node's fragments has a height across lines in @p writingMode, once rounded.
    KRYS_NODISCARD bool HasHeightIn(const painting::FragmentPlacement &placement, const Node &node,
                                    WritingMode writingMode) noexcept
    {
      return std::ranges::any_of(
        placement.FragmentsOf(node), [&](const painting::PlacedFragment &placed)
        { return RoundToInt(writingMode.IsHorizontal() ? placed.Rect.Height() : placed.Rect.Width()) != 0; });
    }

    KRYS_NODISCARD bool HasContentUnder(const painting::FragmentPlacement &placement, const layout::Box &box,
                                        WritingMode writingMode) noexcept
    {
      const auto &tree = placement.Tree();
      const auto *element = DynamicDowncast<layout::ElementBox>(box);
      for (const auto *child = element ? element->FirstChild() : nullptr; child; child = child->NextSibling())
      {
        const auto *node = tree.GeneratingNode(*child);
        if (const auto *text = DynamicDowncast<Text>(node))
        {
          if (!placement.TextRunsOf(*text).empty())
          {
            return true;
          }
        }
        else if (node && tree.BoxOf(*node) == child)
        {
          const auto *childElement = DynamicDowncast<layout::ElementBox>(*child);
          auto isInlineBox = child->IsInlineBox() && !child->IsLineBreakBox();
          if ((!isInlineBox || !childElement || !childElement->FirstChild())
              && HasHeightIn(placement, *node, writingMode))
          {
            return true;
          }
        }
        if (HasContentUnder(placement, *child, writingMode))
        {
          return true;
        }
      }
      return false;
    }

    KRYS_NODISCARD const RenderText *RendererOf(const Text &text) noexcept
    {
      return text.Renderer();
    }
  }

  const css::ComputedStyle *RenderedStyleOf(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      // The document is rendered as the initial containing block.
      const auto *box = Is<Document>(node) ? &placement->Tree().Root() : BoxOf(*placement, node);
      return box ? &box->Style() : nullptr;
    }
    return node.Renderer() ? &node.Renderer()->Style() : nullptr;
  }

  bool IsRendered(const Node &node) noexcept
  {
    return RenderedStyleOf(node) != nullptr;
  }

  bool IsRenderedInline(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      return box && box->IsInlineLevelBox();
    }
    return node.Renderer() && node.Renderer()->IsInline();
  }

  bool IsRenderedLineBreak(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      return box && box->IsLineBreakBox() && !box->IsWordBreakOpportunity();
    }
    return node.Renderer() && node.Renderer()->IsBR();
  }

  bool IsRenderedAtomicBox(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      return box && (box->IsReplacedBox() || box->IsAtomicInlineBox())
             && std::ranges::any_of(placement->FragmentsOf(node),
                                    [](const auto &placed) { return placed.Rect.Height() > 0; });
    }
    const auto *renderer = DynamicDowncast<RenderBox>(node.Renderer());
    return renderer && renderer->IsBlockLevelReplacedOrAtomicInline() && renderer->Height();
  }

  bool IsRenderedContainer(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      return box
             && (box->IsBlockContainer() || box->IsFlexBox() || box->IsGridFormattingContext()
                 || box->IsGridLanesBox());
    }
    const auto *renderer = node.Renderer();
    return Is<RenderBlockFlow>(renderer) || Is<RenderGrid>(renderer) || Is<RenderFlexibleBox>(renderer);
  }

  bool HasRenderedHeight(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      auto isHorizontal = box && box->Style().GetWritingMode().IsHorizontal();
      return box
             && std::ranges::any_of(
               placement->FragmentsOf(node), [&](const auto &placed)
               { return (isHorizontal ? placed.Rect.Height() : placed.Rect.Width()) > 0; });
    }
    const auto *renderer = DynamicDowncast<RenderBox>(node.Renderer());
    return renderer && renderer->LogicalHeight();
  }

  bool HasRenderedContent(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      return box && HasContentUnder(*placement, *box, box->Style().GetWritingMode());
    }
    const auto *renderer = DynamicDowncast<RenderElement>(node.Renderer());
    return renderer && Position::HasRenderedNonAnonymousDescendantsWithHeight(*renderer);
  }

  bool IsOnLine(const Node &node) noexcept
  {
    if (const auto *text = DynamicDowncast<Text>(node))
    {
      return HasRenderedText(*text);
    }
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      return box && (box->IsAtomicInlineBox() || box->IsLineBreakBox())
             && !placement->FragmentsOf(node).empty();
    }
    if (const auto *lineBreak = DynamicDowncast<RenderLineBreak>(node.Renderer()))
    {
      return static_cast<bool>(inline_iterator::BoxFor(*lineBreak));
    }
    const auto *renderer = DynamicDowncast<RenderBox>(node.Renderer());
    return renderer && inline_iterator::BoxFor(*renderer);
  }

  namespace
  {
    KRYS_NODISCARD bool IsTable(const layout::Box &box) noexcept
    {
      return box.Style().Display() == css::computed::Display::Table || box.IsInlineTableBox();
    }

    /// @brief Whether @p isBox says so of the box @p node is rendered as, if the box layout's in use, or else
    /// @p isRenderer of its renderer.
    template <typename TIsBox, typename TIsRenderer>
    KRYS_NODISCARD bool IsRenderedAs(const Node &node, TIsBox &&isBox, TIsRenderer &&isRenderer) noexcept
    {
      if (const auto *placement = painting::PlacementOf(node))
      {
        const auto *box = BoxOf(*placement, node);
        return box && isBox(*box);
      }
      const auto *renderer = node.Renderer();
      return renderer && isRenderer(static_cast<const RenderObject &>(*renderer));
    }

    KRYS_NODISCARD LayoutUnit MarginAfter(const layout::BoxFragment &fragment) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      auto margin = fragment.Margin.After(box.Style().GetWritingMode());
      // Its last child's goes past its end unless something's between them.
      auto isHorizontal = box.Style().GetWritingMode().IsHorizontal();
      auto touches = isHorizontal ? fragment.ContentBoxRect.MaxY() == fragment.BorderBoxRect.Height()
                                  : fragment.ContentBoxRect.MaxX() == fragment.BorderBoxRect.Width();
      if (!touches || !fragment.Lines.empty() || !box.IsBlockContainer() || !box.IsOverflowVisible())
      {
        return margin;
      }
      auto last = std::ranges::find_if(fragment.Children.rbegin(), fragment.Children.rend(),
                                       [](const auto &child) { return child.GeneratingBox->IsInFlow(); });
      return last == fragment.Children.rend() ? margin : std::max(margin, MarginAfter(*last));
    }
  }

  bool IsRenderedAsTable(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box) { return IsTable(box); },
      [](const RenderObject &renderer) { return renderer.IsRenderTable(); });
  }

  bool IsRenderedAsTableCell(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box) { return box.IsTableCell(); },
      [](const RenderObject &renderer) { return renderer.IsRenderTableCell(); });
  }

  bool IsRenderedAsTablePart(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box) { return box.IsInternalTableBox(); },
      [](const RenderObject &renderer)
      {
        return renderer.IsRenderTableCell() || renderer.IsRenderTableRow() || renderer.IsRenderTableSection()
               || renderer.IsRenderTableCol();
      });
  }

  bool IsRenderedAsTableRow(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box) { return box.IsTableRow(); },
      [](const RenderObject &renderer) { return renderer.IsRenderTableRow(); });
  }

  bool IsRenderedAsTableSection(const Node &node) noexcept
  {
    return IsRenderedAs(
      node,
      [](const layout::Box &box) { return box.IsTableHeader() || box.IsTableBody() || box.IsTableFooter(); },
      [](const RenderObject &renderer) { return renderer.IsRenderTableSection(); });
  }

  bool IsRenderedAsInlineBox(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box)
      { return box.IsInlineBox() && !box.IsInlineTextBox() && !box.IsLineBreakBox(); },
      [](const RenderObject &renderer) { return renderer.IsRenderInline(); });
  }

  Maybe<bool> HasContentOnLines(const Node &node) noexcept
  {
    if (!IsRenderedAsBlockContainer(node))
    {
      return null;
    }
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = DynamicDowncast<layout::ElementBox>(BoxOf(*placement, node));
      for (const auto *child = box ? box->FirstChild() : nullptr; child; child = child->NextSibling())
      {
        if (child->IsInFlow() && child->IsBlockLevelBox())
        {
          return null;
        }
      }
      auto hasContent = false;
      for (const auto &placed : placement->FragmentsOf(node))
      {
        if (!placed.IsBox())
        {
          continue;
        }
        for (const auto &line : placed.Fragment->Lines)
        {
          if (line.HeldBlock)
          {
            return null;
          }
          hasContent = hasContent
                       || std::ranges::any_of(line.Items,
                                              [](const layout::InlineFragment &item)
                                              {
                                                return !item.GeneratingBox->IsInlineBox()
                                                       || item.GeneratingBox->IsInlineTextBox()
                                                       || item.GeneratingBox->IsLineBreakBox();
                                              });
        }
      }
      return hasContent;
    }
    const auto &block = Downcast<RenderBlockFlow>(*node.Renderer());
    return block.ChildrenInline() && !block.HasBlocksInInlineLayout()
             ? Maybe<bool>(block.HasContentfulInlineLine())
             : null;
  }

  bool IsRenderedAsBlockTableRow(const Node &node) noexcept
  {
    return IsRenderedAs(
      node,
      [](const layout::Box &box)
      {
        const auto *table = &box;
        while (!IsTable(*table) && !Is<layout::InitialContainingBlock>(*table))
        {
          table = &table->Parent();
        }
        return box.IsTableRow() && !table->IsInlineLevelBox();
      },
      [](const RenderObject &renderer)
      {
        const auto *row = DynamicDowncast<RenderTableRow>(renderer);
        return row && row->Table() && !row->Table()->IsInline();
      });
  }

  bool HasTableCellBefore(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *cell = BoxOf(*placement, node);
      if (!cell || !cell->IsTableCell())
      {
        return false;
      }
      auto hasBefore = [](const layout::Box &box, auto &&isOne)
      {
        for (const auto *other = box.PreviousSibling(); other; other = other->PreviousSibling())
        {
          if (isOne(*other))
          {
            return true;
          }
        }
        return false;
      };
      auto isCell = [](const layout::Box &box)
      {
        return box.IsTableCell();
      };
      auto isRow = [](const layout::Box &box)
      {
        return box.IsTableRow();
      };
      auto hasRow = [&](const layout::Box &box)
      {
        const auto *group = DynamicDowncast<layout::ElementBox>(box);
        const auto *last = group ? group->LastChild() : nullptr;
        return last && (isRow(*last) || hasBefore(*last, isRow));
      };
      // There's one above it if there's a row above its own.
      const auto &row = cell->Parent();
      return hasBefore(*cell, isCell) || hasBefore(row, isRow) || hasBefore(row.Parent(), hasRow);
    }
    const auto *cell = DynamicDowncast<RenderTableCell>(node.Renderer());
    const auto *table = cell ? cell->Table() : nullptr;
    return table && (table->CellBefore(cell) || table->CellAbove(cell));
  }

  bool IsRenderedAsImage(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box) { return box.IsImage(); },
      [](const RenderObject &renderer) { return renderer.IsRenderImage(); });
  }

  bool IsRenderedAsBlockContainer(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box)
      { return box.IsBlockContainer() && !box.IsFlexBox() && !box.IsGridFormattingContext(); },
      [](const RenderObject &renderer) { return renderer.IsRenderBlockFlow(); });
  }

  bool IsRenderedAsBlockInFlow(const Node &node) noexcept
  {
    return !IsRenderedInline(node)
           && IsRenderedAs(
             node,
             [](const layout::Box &box)
             {
               return (box.IsBlockContainer() || box.IsFlexBox() || box.IsGridFormattingContext()
                       || box.IsGridLanesBox() || IsTable(box))
                      && !box.IsFloatingOrOutOfFlowPositioned() && !box.IsBodyBox();
             },
             [](const RenderObject &renderer)
             {
               return Is<RenderBlock>(renderer) && !renderer.IsFloatingOrOutOfFlowPositioned()
                      && !renderer.IsBody();
             });
  }

  bool IsRenderedOutOfFlow(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box) { return box.IsOutOfFlowPositioned(); },
      [](const RenderObject &renderer)
      { return !renderer.IsRenderTextOrLineBreak() && renderer.IsOutOfFlowPositioned(); });
  }

  bool ClipsAllContent(const Node &node, bool byBorderBox) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      return box && !box->IsInlineBox() && !box->IsOverflowVisible()
             && std::ranges::all_of(placement->FragmentsOf(node),
                                    [&](const painting::PlacedFragment &placed)
                                    {
                                      return placed.IsBox()
                                             && (byBorderBox ? placed.Fragment->BorderBoxRect
                                                             : placed.Fragment->ContentBoxRect)
                                                  .IsEmpty();
                                    });
    }
    const auto *renderer = DynamicDowncast<RenderBox>(node.Renderer());
    return renderer && renderer->HasNonVisibleOverflow()
           && (byBorderBox ? renderer->Size() : renderer->ContentBoxSize()).IsEmpty();
  }

  bool SkipsRenderedContent(const Node &node) noexcept
  {
    if (painting::PlacementOf(node))
    {
      const auto *element = DynamicDowncast<Element>(node);
      const auto *style = element ? RenderedStyleOf(node) : nullptr;
      return style && css::used::IsSkippedContentRoot(*style, *element);
    }
    const auto *renderer = DynamicDowncast<RenderBox>(node.Renderer());
    return renderer && IsSkippedContentRoot(*renderer);
  }

  bool IsSkippedInRendering(const Node &node) noexcept
  {
    if (painting::PlacementOf(node))
    {
      for (const auto *ancestor = node.ParentElementInComposedTree(); ancestor;
           ancestor = ancestor->ParentElementInComposedTree())
      {
        if (SkipsRenderedContent(*ancestor))
        {
          return true;
        }
      }
      return false;
    }
    return node.Renderer() && node.Renderer()->IsSkippedContent();
  }

  bool IsInSkippedContent(const Node &node) noexcept
  {
    for (const auto *ancestor = node.ParentElementInComposedTree(); ancestor;
         ancestor = ancestor->ParentElementInComposedTree())
    {
      const auto *style = ancestor->ExistingComputedStyle();
      if (style && css::used::IsSkippedContentRoot(*style, *ancestor))
      {
        return true;
      }
    }
    return false;
  }

  LayoutUnit RenderedMarginAfter(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      auto fragments = placement->FragmentsOf(node);
      return fragments.empty() || !fragments.back().IsBox() ? 0_lu : MarginAfter(*fragments.back().Fragment);
    }
    const auto *renderer = DynamicDowncast<RenderBox>(node.Renderer());
    return renderer ? renderer->CollapsedMarginAfter() : 0_lu;
  }

  RenderedText RenderedTextOf(const Text &text, RenderedTextForm form) noexcept
  {
    auto rendered = RenderedText {};
    if (const auto *placement = painting::PlacementOf(text))
    {
      const auto &tree = placement->Tree();
      for (const auto *box : tree.TextBoxesOf(text))
      {
        rendered.Characters += Downcast<layout::InlineTextBox>(*box).Content();
      }
      if (form == RenderedTextForm::Original || rendered.Characters.size() != text.Length())
      {
        // FIXME: Where `text-transform` changes how long it is, what shows is what's in the document.
        rendered.Characters = utf8_string(utf8_stringview(text.Data()));
      }
      for (const auto &run : placement->TextRunsOf(text))
      {
        auto isVisible =
          !run.Placed->Item || run.Placed->Item->Style().Visibility() == css::computed::Visibility::Visible;
        rendered.Runs.push_back({run.Start, run.End, isVisible});
      }
      return rendered;
    }
    auto add = [&](const RenderText &renderer, uint32 offset)
    {
      rendered.Characters += form == RenderedTextForm::Original ? renderer.OriginalText()
                             : form == RenderedTextForm::WithBackslashes
                               ? renderer.TextWithoutConvertingBackslashToYenSymbol()
                               : renderer.Text();
      auto isVisible = renderer.Style().Visibility() == css::computed::Visibility::Visible;
      for (auto [box, orderCache] = inline_iterator::FirstTextBoxInLogicalOrderFor(renderer); box;
           box = inline_iterator::NextTextBoxInLogicalOrder(box, orderCache))
      {
        rendered.Runs.push_back({offset + box->Start(), offset + box->End(), isVisible});
      }
    };
    const auto *renderer = RendererOf(text);
    if (!renderer)
    {
      return rendered;
    }
    // A first letter's text is a renderer's of its own, and offsets into the rest leave it out.
    const auto *fragment = DynamicDowncast<RenderTextFragment>(*renderer);
    const auto *firstLetter = fragment ? fragment->FirstLetter() : nullptr;
    for (const auto *child = firstLetter ? firstLetter->FirstChild() : nullptr; child;
         child = child->NextSibling())
    {
      if (const auto *letter = DynamicDowncast<RenderText>(*child))
      {
        add(*letter, 0);
        break;
      }
    }
    if (form == RenderedTextForm::Original && fragment)
    {
      rendered.Characters = utf8_string(utf8_stringview(text.Data()).substr(0, fragment->Start()));
    }
    add(*renderer, fragment ? static_cast<uint32>(fragment->Start()) : 0);
    return rendered;
  }

  bool IsRenderedAsListItem(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box) { return box.Style().Display() == css::computed::Display::ListItem; },
      [](const RenderObject &renderer) { return renderer.IsRenderListItem(); });
  }

  bool HasRenderedChildren(const Node &node) noexcept
  {
    return IsRenderedAs(
      node,
      [](const layout::Box &box)
      {
        const auto *element = DynamicDowncast<layout::ElementBox>(box);
        return element && element->FirstChild();
      },
      [](const RenderObject &renderer)
      {
        const auto *element = DynamicDowncast<RenderElement>(renderer);
        return element && element->FirstChild();
      });
  }

  bool CanHaveRenderedChildren(const Node &node) noexcept
  {
    return IsRenderedAs(
      node, [](const layout::Box &box)
      { return !box.IsInlineTextBox() && !box.IsLineBreakBox() && !box.IsReplacedBox(); },
      [](const RenderObject &renderer) { return renderer.CanHaveChildren(); });
  }

  bool IsRenderedAsEmptyTableCell(const Node &node) noexcept
  {
    return IsRenderedAs(
      node,
      [](const layout::Box &box)
      {
        const auto *cell = DynamicDowncast<layout::ElementBox>(box);
        const auto *child = cell ? cell->FirstChild() : nullptr;
        return box.IsTableCell() && (!child || (child->IsLineBreakBox() && !child->NextSibling()));
      },
      [](const RenderObject &renderer)
      {
        const auto *cell = DynamicDowncast<RenderTableCell>(renderer);
        const auto *child = cell ? cell->FirstChild() : nullptr;
        return cell && (!child || (child->IsBR() && !child->NextSibling()));
      });
  }

  bool IsRenderedAsFlatTableCell(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      return IsRenderedAsTableCell(node)
             && std::ranges::none_of(
               placement->FragmentsOf(node), [](const painting::PlacedFragment &placed)
               { return placed.IsBox() && placed.Fragment->ContentBoxRect.Height() > 0_lu; });
    }
    const auto *cell = DynamicDowncast<RenderTableCell>(node.Renderer());
    return cell && cell->ContentBoxHeight() <= 0_lu;
  }

  namespace
  {
    /// @brief Whether an inline box in @p style has the same effect on its lines as what it's in, in
    /// @p parentStyle, has.
    KRYS_NODISCARD bool HasSameLineMetrics(const css::ComputedStyle &style,
                                           const css::ComputedStyle &parentStyle) noexcept
    {
      return style.GetFontCascade().MetricsOfPrimaryFont().HasSameRoundedLineMetrics(
               parentStyle.GetFontCascade().MetricsOfPrimaryFont())
             && style.SpecifiedLineHeight() == parentStyle.SpecifiedLineHeight();
    }

    KRYS_NODISCARD bool IsPlainInlineBox(const layout::Box &box, bool checksFonts) noexcept
    {
      auto isInlineBox = [](const layout::Box &other)
      {
        return other.IsInlineBox() && !other.IsInlineTextBox() && !other.IsLineBreakBox();
      };
      auto isOnBaseline = [](const css::ComputedStyle &style)
      {
        return HoldsAlternative<css::keywords::Baseline>(style.VerticalAlign());
      };
      if (!isInlineBox(box))
      {
        return false;
      }
      const auto &parent = box.Parent();
      const auto *child = Downcast<layout::ElementBox>(box).FirstChild();
      auto holdsOnlyLineBreak = child && child->IsLineBreakBox() && !child->NextSibling();
      return (!isInlineBox(parent) || (IsPlainInlineBox(parent, checksFonts) && isOnBaseline(parent.Style())))
             && isOnBaseline(box.Style()) && box.Style().TextEmphasisStyle().IsNone() && !holdsOnlyLineBreak
             && (!checksFonts
                 || (HasSameLineMetrics(box.Style(), parent.Style()) && isOnBaseline(box.FirstLineStyle())
                     && HasSameLineMetrics(box.FirstLineStyle(), parent.FirstLineStyle())));
    }
  }

  bool IsRenderedAsPlainInlineBox(const Node &node) noexcept
  {
    return IsRenderedAs(
      node,
      [&](const layout::Box &box) { return IsPlainInlineBox(box, node.NodeDocument().InNoQuirksMode()); },
      [](const RenderObject &renderer)
      {
        const auto *renderInline = DynamicDowncast<RenderInline>(renderer);
        return renderInline && !renderInline->MayAffectLayout();
      });
  }

  bool IsOnlyCollapsibleWhiteSpace(const Text &text) noexcept
  {
    const auto *style = RenderedStyleOf(text);
    return style
           && std::ranges::all_of(
             RenderedTextOf(text).Characters, [&](char8 character)
             { return css::computed::IsCollapsibleWhiteSpace(*style, static_cast<char16_t>(character)); });
  }

  Element *RenderedContainingBlockOf(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *box = BoxOf(*placement, node);
      if (!box || Is<layout::InitialContainingBlock>(*box))
      {
        return nullptr;
      }
      const auto *block = &box->Parent();
      while (block->IsInlineBox() && !Is<layout::InitialContainingBlock>(*block))
      {
        block = &block->Parent();
      }
      return DynamicDowncast<Element>(placement->Tree().GeneratingNode(*block));
    }
    const auto *block = node.Renderer() ? node.Renderer()->ContainingBlock() : nullptr;
    return block ? block->GetElement() : nullptr;
  }

  LayoutUnit RenderedClientHeight(const Element &element) noexcept
  {
    if (const auto *placement = painting::PlacementOf(element))
    {
      auto box = painting::ClientBoxOf(*placement, element);
      return box ? box->Height() : 0_lu;
    }
    const auto *renderer = DynamicDowncast<RenderBox>(element.Renderer());
    return renderer ? renderer->ClientHeight() : 0_lu;
  }

  namespace
  {
    KRYS_NODISCARD const painting::PlacedFragment *
      FirstBoxFragmentOf(const painting::FragmentPlacement &placement, const Element &element) noexcept
    {
      auto fragments = placement.FragmentsOf(element);
      auto placed = std::ranges::find_if(fragments, &painting::PlacedFragment::IsBox);
      return placed != fragments.end() ? &*placed : nullptr;
    }
  }

  LayoutSize RenderedSizeOf(const Element &element) noexcept
  {
    if (const auto *placement = painting::PlacementOf(element))
    {
      const auto *placed = FirstBoxFragmentOf(*placement, element);
      return placed ? painting::UsedSizeOf(*placed->Fragment, false) : LayoutSize {};
    }
    const auto *box = element.GetRenderBox();
    return box ? box->Size() : LayoutSize {};
  }

  Maybe<PointF> PointInRenderedBox(const Element &element, PointF pointInDocument) noexcept
  {
    if (const auto *placement = painting::PlacementOf(element))
    {
      const auto *placed = FirstBoxFragmentOf(*placement, element);
      auto scrollPosition = PointF(element.NodeDocument().View()->GetScrollPosition());
      auto inSpace = placed ? placement->FromView(*placed, pointInDocument - ToSizeF(scrollPosition)) : null;
      return inSpace ? Maybe<PointF>(PointF(*inSpace - ToSizeF(placed->Rect.Location()))) : null;
    }
    const auto *box = element.GetRenderBox();
    return box ? Maybe<PointF>(box->AbsoluteToLocal(pointInDocument, MapCoordinatesMode::UseTransforms))
               : null;
  }

  namespace
  {
    /// @brief The rectangle around @p fragments, from the top left of @p document.
    KRYS_NODISCARD RectF BoundsInDocument(const painting::FragmentPlacement &placement,
                                          Span<const painting::PlacedFragment> fragments,
                                          const Document &document) noexcept
    {
      auto bounds = Maybe<RectF> {};
      for (const auto &placed : fragments)
      {
        const auto box = placement.ToView(placed, placed.Rect).BoundingBox();
        bounds = bounds ? UnionRect(*bounds, box) : box;
      }
      if (bounds)
      {
        bounds->MoveBy(PointF(document.View()->GetScrollPosition()));
      }
      return bounds.value_or(RectF {});
    }

    /// @brief Where @p box is, if it's on a line of @p fragment, whose border box is at @p offset, or of a
    /// block in it.
    KRYS_NODISCARD Maybe<LayoutRect> RectOnLines(const layout::BoxFragment &fragment, const layout::Box &box,
                                                 LayoutPoint offset) noexcept
    {
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox.get() == &box)
          {
            auto rect = item.Rect;
            rect.MoveBy(offset);
            return rect;
          }
        }
      }
      for (const auto &child : fragment.Children)
      {
        if (auto rect = RectOnLines(child, box, offset + ToLayoutSize(child.BorderBoxRect.Location())))
        {
          return rect;
        }
      }
      return null;
    }

    KRYS_NODISCARD const RenderListMarker *MarkerRendererOf(const Element &item) noexcept
    {
      const auto *listItem = DynamicDowncast<RenderListItem>(item.Renderer());
      return listItem ? listItem->MarkerRenderer() : nullptr;
    }

    void AppendTextUnder(const layout::Box &box, utf8_string &text) noexcept
    {
      if (const auto *textBox = DynamicDowncast<layout::InlineTextBox>(box))
      {
        text += textBox->Content();
        return;
      }
      const auto *element = DynamicDowncast<layout::ElementBox>(box);
      for (const auto *child = element ? element->FirstChild() : nullptr; child; child = child->NextSibling())
      {
        if (!child->IsListMarkerBox())
        {
          AppendTextUnder(*child, text);
        }
      }
    }
  }

  utf8_string ShownTextOf(const Text &text) noexcept
  {
    const auto *placement = painting::PlacementOf(text);
    if (!placement)
    {
      return RenderedTextOf(text).Characters;
    }
    auto shown = utf8_string {};
    for (const auto *box : placement->Tree().TextBoxesOf(text))
    {
      shown += Downcast<layout::InlineTextBox>(*box).Content();
    }
    return shown;
  }

  bool HasListMarker(const Element &item) noexcept
  {
    if (const auto *placement = painting::PlacementOf(item))
    {
      return placement->Tree().ListMarkerOf(item) != nullptr;
    }
    return MarkerRendererOf(item) != nullptr;
  }

  utf8_string ListMarkerText(const Element &item) noexcept
  {
    if (const auto *placement = painting::PlacementOf(item))
    {
      const auto *marker = placement->Tree().ListMarkerOf(item);
      return marker ? utf8_string(placement->Tree().MarkerText(*marker)) : utf8_string {};
    }
    const auto *marker = MarkerRendererOf(item);
    return marker ? utf8_string(marker->TextWithSuffix()) : utf8_string {};
  }

  RectF ListMarkerBoundsInDocument(const Element &item) noexcept
  {
    if (const auto *placement = painting::PlacementOf(item))
    {
      const auto *marker = placement->Tree().ListMarkerOf(item);
      for (const auto &placed :
           marker ? placement->FragmentsOf(item) : Span<const painting::PlacedFragment> {})
      {
        if (auto rect = placed.IsBox() ? RectOnLines(*placed.Fragment, *marker, {}) : null)
        {
          rect->MoveBy(LayoutPoint(placed.Rect.Location()));
          auto bounds = placement->ToView(placed, RectF(*rect)).BoundingBox();
          bounds.MoveBy(PointF(item.NodeDocument().View()->GetScrollPosition()));
          return bounds;
        }
      }
      return {};
    }
    const auto *marker = MarkerRendererOf(item);
    return marker ? RectF(marker->AbsoluteBoundingBoxRect()) : RectF {};
  }

  utf8_string GeneratedTextOf(const Element &pseudoElement) noexcept
  {
    const auto *style = RenderedStyleOf(pseudoElement);
    const auto *content = style ? style->Content().TryData() : nullptr;
    if (!content)
    {
      return {};
    }
    if (content->AltText)
    {
      return utf8_string(utf8_stringview(*content->AltText));
    }
    auto text = utf8_string {};
    if (const auto *placement = painting::PlacementOf(pseudoElement))
    {
      AppendTextUnder(*BoxOf(*placement, pseudoElement), text);
      return text;
    }
    const auto *renderer = pseudoElement.Renderer();
    for (const auto *descendant = renderer->FirstChildSlow(); descendant;
         descendant = descendant->NextInPreOrder(renderer))
    {
      if (const auto *textRenderer = DynamicDowncast<RenderText>(*descendant))
      {
        text += textRenderer->Text();
      }
    }
    return text;
  }

  namespace
  {
    /// @brief The rectangle around @p text, from the top left of the document, if it's in an SVG `<text>`:
    /// it has no fragments then.
    KRYS_NODISCARD RectF SVGTextBoundsInDocument(const painting::FragmentPlacement &placement,
                                                 const Text &text) noexcept
    {
      auto bounds = Maybe<RectF> {};
      for (const auto &quad : placement.QuadsOfText(text, 0, text.Length()))
      {
        bounds = bounds ? UnionRect(*bounds, quad.BoundingBox()) : quad.BoundingBox();
      }
      if (bounds)
      {
        bounds->MoveBy(PointF(text.NodeDocument().View()->GetScrollPosition()));
      }
      return bounds.value_or(RectF {});
    }
  }

  RectF RenderedBoundsInDocument(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      const auto *text = DynamicDowncast<Text>(node);
      if (text && placement->FragmentsOf(*text).empty())
      {
        return SVGTextBoundsInDocument(*placement, *text);
      }
      return Is<Document>(node)
               ? RectF(placement->Root().BorderBoxRect)
               : BoundsInDocument(*placement, placement->FragmentsOf(node), node.NodeDocument());
    }
    return node.Renderer() ? RectF(node.Renderer()->AbsoluteBoundingBoxRect()) : RectF {};
  }

  Maybe<RevealedArea> RevealedAreaOf(const Element &element) noexcept
  {
    const auto *style = RenderedStyleOf(element);
    if (!style)
    {
      return null;
    }
    auto area = RevealedArea {};
    if (const auto *placement = painting::PlacementOf(element))
    {
      const auto fragments = placement->FragmentsOf(element);
      area.Bounds = EnclosingLayoutRect(RenderedBoundsInDocument(element));
      area.IsFixed = !fragments.empty() && painting::IsInFixedBox(fragments.front().GeneratingBox());
      // It's around the bounding box of the transformed border box.
      area.WithScrollMargin = area.Bounds;
      Expand(area.WithScrollMargin,
             css::ExtentForRect(style->GetScrollMarginBox(), area.Bounds, style->UsedZoomForLength()));
    }
    else if (const auto *renderer = element.Renderer())
    {
      std::tie(area.WithScrollMargin, area.Bounds) =
        renderer->AbsoluteAnchorRectWithScrollMargin(&area.IsFixed);
    }
    return area;
  }

  bool IsRenderedIn(const Node &node, const LayoutRect &rect) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      auto inView = RectF(rect);
      inView.MoveBy(-PointF(node.NodeDocument().View()->GetScrollPosition()));
      if (Is<Document>(node))
      {
        return !inView.IsEmpty();
      }
      if (const auto *text = DynamicDowncast<Text>(node); text && placement->FragmentsOf(*text).empty())
      {
        const auto *element = text->ParentElement();
        return element && RectF(rect).Intersects(SVGTextBoundsInDocument(*placement, *text))
               && IsRenderedIn(*element, rect);
      }
      return std::ranges::any_of(placement->FragmentsOf(node),
                                 [&](const painting::PlacedFragment &placed)
                                 {
                                   auto shown = placement->ClippedRectOf(
                                     placed, placed.Rect, nullptr,
                                     [](const painting::FragmentOverflowClip &clip)
                                     { return RectF(painting::FragmentOverflowClipRect(clip)); });
                                   return shown && !shown->IsEmpty() && inView.Intersects(*shown);
                                 });
    }
    const auto *renderer = node.Renderer();
    return renderer && rect.Intersects(renderer->AbsoluteClippedOverflowRectForSpatialNavigation());
  }

  RectEdges<LayoutUnit> RenderedBordersOf(const Element &element) noexcept
  {
    if (const auto *placement = painting::PlacementOf(element))
    {
      const auto *placed = FirstBoxFragmentOf(*placement, element);
      return placed ? painting::FragmentBorderWidths(*placed->Fragment) : RectEdges<LayoutUnit> {};
    }
    const auto *renderer = DynamicDowncast<RenderBox>(element.Renderer());
    return renderer ? RectEdges<LayoutUnit> {renderer->BorderTop(), renderer->BorderRight(),
                                             renderer->BorderBottom(), renderer->BorderLeft()}
                    : RectEdges<LayoutUnit> {};
  }

  text::TextDirection RenderedDirectionAt(const Node &node) noexcept
  {
    if (const auto *placement = painting::PlacementOf(node))
    {
      for (const auto *box = BoxOf(*placement, node); box && !Is<layout::InitialContainingBlock>(*box);
           box = &box->Parent())
      {
        if (box->IsBlockContainer())
        {
          return box->Style().GetWritingMode().BidiDirection();
        }
      }
      return text::TextDirection::LTR;
    }
    for (const auto *renderer = static_cast<const RenderObject *>(node.Renderer()); renderer;
         renderer = renderer->Parent())
    {
      if (const auto *blockFlow = DynamicDowncast<RenderBlockFlow>(*renderer))
      {
        return blockFlow->Style().GetWritingMode().BidiDirection();
      }
    }
    return text::TextDirection::LTR;
  }

  bool HasRenderedText(const Text &text) noexcept
  {
    if (const auto *placement = painting::PlacementOf(text))
    {
      return !placement->TextRunsOf(text).empty();
    }
    const auto *renderer = RendererOf(text);
    return renderer && inline_iterator::LineLeftmostTextBoxFor(*renderer);
  }

  uint32 FirstRenderedOffset(const Text &text) noexcept
  {
    if (const auto *placement = painting::PlacementOf(text))
    {
      auto runs = placement->TextRunsOf(text);
      return runs.empty() ? 0 : runs.front().Start;
    }
    const auto *renderer = RendererOf(text);
    return renderer ? static_cast<uint32>(renderer->CaretMinOffset()) : 0;
  }

  uint32 LastRenderedOffset(const Text &text) noexcept
  {
    if (const auto *placement = painting::PlacementOf(text))
    {
      auto runs = placement->TextRunsOf(text);
      return runs.empty() ? static_cast<uint32>(text.Length()) : runs.back().End;
    }
    const auto *renderer = RendererOf(text);
    return renderer ? static_cast<uint32>(renderer->CaretMaxOffset()) : static_cast<uint32>(text.Length());
  }

  bool HasCaretAt(const Text &text, uint32 offset) noexcept
  {
    if (const auto *placement = painting::PlacementOf(text))
    {
      // After a line break is on the next line.
      auto isBesideOne = std::ranges::any_of(
        placement->TextRunsOf(text), [&](const auto &run)
        { return offset >= run.Start && (run.IsLineBreak ? offset < run.End : offset <= run.End); });
      auto at = static_cast<int32>(offset);
      return isBesideOne && (!offset || NextCharacterOffset(text, PreviousCharacterOffset(text, at)) == at);
    }
    const auto *renderer = RendererOf(text);
    return renderer && renderer->ContainsCaretOffset(offset);
  }

  bool IsRenderedCharacterAt(const Text &text, uint32 offset) noexcept
  {
    if (const auto *placement = painting::PlacementOf(text))
    {
      return std::ranges::any_of(placement->TextRunsOf(text),
                                 [&](const auto &run) { return offset >= run.Start && offset < run.End; });
    }
    const auto *renderer = RendererOf(text);
    return renderer && renderer->ContainsRenderedCharacterOffset(offset);
  }

  uint32 RenderedLengthBefore(const Text &text, uint32 offset) noexcept
  {
    if (const auto *placement = painting::PlacementOf(text))
    {
      auto length = 0u;
      for (const auto &run : placement->TextRunsOf(text))
      {
        length += std::clamp(offset, run.Start, run.End) - run.Start;
      }
      return length;
    }
    const auto *renderer = RendererOf(text);
    return renderer ? renderer->CountRenderedCharacterOffsetsUntil(offset) : 0;
  }

  bool IsAfterRenderedCharacter(const Text &text, uint32 offset) noexcept
  {
    if (const auto *placement = painting::PlacementOf(text))
    {
      auto runs = placement->TextRunsOf(text);
      for (size_t index = 0; index < runs.size(); ++index)
      {
        const auto &run = runs[index];
        auto wraps = index + 1 < runs.size() && runs[index + 1].Line != run.Line;
        if ((offset > run.Start && offset <= run.End) || (wraps && offset == run.End + 1))
        {
          return true;
        }
      }
      return false;
    }
    const auto *renderer = RendererOf(text);
    if (!renderer)
    {
      return false;
    }
    auto [box, orderCache] = inline_iterator::FirstTextBoxInLogicalOrderFor(*renderer);
    while (box)
    {
      if (offset > box->Start() && offset <= box->End())
      {
        return true;
      }
      auto next = inline_iterator::NextTextBoxInLogicalOrder(box, orderCache);
      if (offset == box->End() + 1 && next && box->GetLineBox() != next->GetLineBox())
      {
        return true;
      }
      box = next;
    }
    return false;
  }

  bool IsBeforeRenderedCharacter(const Text &text, uint32 offset) noexcept
  {
    if (const auto *placement = painting::PlacementOf(text))
    {
      auto runs = placement->TextRunsOf(text);
      for (size_t index = 0; index < runs.size(); ++index)
      {
        const auto &run = runs[index];
        auto wraps = index + 1 < runs.size() && runs[index + 1].Line != run.Line;
        if ((offset >= run.Start && offset < run.End)
            || (offset == run.End && (wraps || run.Start == run.End)))
        {
          return true;
        }
      }
      return false;
    }
    const auto *renderer = RendererOf(text);
    if (!renderer)
    {
      return false;
    }
    auto [box, orderCache] = inline_iterator::FirstTextBoxInLogicalOrderFor(*renderer);
    while (box)
    {
      if ((offset >= box->Start() && offset < box->End()) || (!box->Length() && offset == box->Start()))
      {
        return true;
      }
      auto next = inline_iterator::NextTextBoxInLogicalOrder(box, orderCache);
      if (offset == box->End() && next && box->GetLineBox() != next->GetLineBox())
      {
        return true;
      }
      box = next;
    }
    return false;
  }

  int32 PreviousCharacterOffset(const Node &node, int32 offset) noexcept
  {
    if (painting::PlacementOf(node))
    {
      const auto *text = DynamicDowncast<Text>(node);
      auto preceding = text ? text::TextBreakIterator(text->Data(), text::TextBreakUnit::GraphemeCluster)
                                .Preceding(static_cast<uint32>(offset))
                            : null;
      return preceding ? static_cast<int32>(*preceding) : offset - 1;
    }
    return node.Renderer() ? node.Renderer()->PreviousOffset(offset) : offset - 1;
  }

  int32 NextCharacterOffset(const Node &node, int32 offset) noexcept
  {
    if (painting::PlacementOf(node))
    {
      const auto *text = DynamicDowncast<Text>(node);
      auto following = text ? text::TextBreakIterator(text->Data(), text::TextBreakUnit::GraphemeCluster)
                                .Following(static_cast<uint32>(offset))
                            : null;
      return following ? static_cast<int32>(*following) : offset + 1;
    }
    return node.Renderer() ? node.Renderer()->NextOffset(offset) : offset + 1;
  }

  int32 PreviousOffsetForDeletion(const Node &node, int32 offset) noexcept
  {
    if (painting::PlacementOf(node))
    {
      return Is<Text>(node) ? std::max(0, PreviousCharacterOffset(node, offset)) : offset - 1;
    }
    return node.Renderer() ? node.Renderer()->PreviousOffsetForBackwardDeletion(offset) : offset - 1;
  }
}
