#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Text/TextBreakIterator.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLogicalOrderTraversal.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorTextBox.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderFlexibleBox.hpp"
#include "Krystal.Web/Rendering/RenderLineBreak.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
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
      const auto *box = BoxOf(*placement, node);
      return box ? &box->Style() : nullptr;
    }
    return node.Renderer() ? &node.Renderer()->Style() : nullptr;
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
