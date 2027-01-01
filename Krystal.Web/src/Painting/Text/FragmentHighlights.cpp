#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/CSS/Resolution/PendingResources.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/UI/Used/UserSelect.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Text/SelectionPainting.hpp"
#include <algorithm>
#include <limits>

namespace krys::web::painting
{
  namespace
  {
    /// @brief Where the highlight from @p start to @p end starts and ends in @p node, a text node: offsets
    /// into its text, the same if it doesn't cover any of it.
    KRYS_NODISCARD Pair<uint64, uint64> FragmentHighlightRangeInNode(const dom::BoundaryPoint &start,
                                                                     const dom::BoundaryPoint &end,
                                                                     Node &node) noexcept
    {
      constexpr auto past = std::numeric_limits<uint64>::max();
      auto nodeStart = dom::BoundaryPoint {ShareRef(node), 0};
      // A text node has no children, so a point not in it is before or after all of it.
      auto from = start.Container.get() == &node                   ? start.Offset
                  : std::is_lteq(dom::TreeOrder(start, nodeStart)) ? 0
                                                                   : past;
      auto to = end.Container.get() == &node                 ? end.Offset
                : std::is_gt(dom::TreeOrder(end, nodeStart)) ? past
                                                             : 0;
      return {from, std::max(from, to)};
    }
  }

  uint32 FragmentTextOffset(const layout::BoxTree &tree, const layout::InlineFragment &item, uint64 offset,
                            uint32 runLength, uint32 visibleStart, uint32 visibleEnd) noexcept
  {
    // Offsets into the node's text, and from there into what the fragment shows.
    auto boxStart = tree.TextOffset(*item.GeneratingBox);
    auto inContent = offset > boxStart ? offset - boxStart : 0;
    auto inItem = std::clamp<uint64>(inContent, item.TextStart, item.TextEnd) - item.TextStart;
    // Its end takes in a hyphen added after it.
    if (inItem == item.TextEnd - item.TextStart)
    {
      inItem = runLength;
    }
    return std::clamp(static_cast<uint32>(inItem), visibleStart, visibleEnd);
  }

  Node *FragmentTextNode(const layout::BoxTree &tree, const layout::Box &box) noexcept
  {
    if (auto *node = tree.GeneratingNode(box))
    {
      return node;
    }
    auto *node = tree.GeneratingNode(box.Parent());
    return Is<Text>(node) ? node : nullptr;
  }

  dom::BoundaryPoint FragmentBoundaryPoint(const Position &position) noexcept
  {
    return {ShareRef(*position.GetContainerNode()),
            static_cast<uint64>(std::max(0, position.ComputeOffsetInContainerNode()))};
  }

  UniquePtr<css::ComputedStyle> FragmentPseudoElementStyle(Element &element,
                                                           const css::PseudoElementRequest &request) noexcept
  {
    const auto *style = element.ExistingComputedStyle();
    if (!style || !style->HasPseudoStyle(request.GetType()))
    {
      return nullptr;
    }
    auto resolution = element.StyleResolver().StyleForPseudoElement(element, request, {style});
    if (!resolution)
    {
      return nullptr;
    }
    css::LoadPendingResources(*resolution->Style, element.NodeDocument());
    return krys::move(resolution->Style);
  }

  UniquePtr<css::ComputedStyle> FragmentSelectionStyle(Element &element) noexcept
  {
    const auto request = css::PseudoElementRequest(css::PseudoElementType::Selection);
    if (auto style = FragmentPseudoElementStyle(element, request))
    {
      return style;
    }
    const auto *root = dom::TreeTraversal::ContainingShadowRoot(element);
    auto *host = root && root->Mode() == dom::ShadowRootMode::UserAgent
                   ? dom::TreeTraversal::ShadowHost(element)
                   : nullptr;
    return host ? FragmentPseudoElementStyle(*host, request) : nullptr;
  }

  Maybe<FragmentSelection> CollectFragmentSelection(const layout::InlineFragment &item, uint32 runLength,
                                                    uint32 visibleStart, uint32 visibleEnd,
                                                    const FragmentPaintScope &scope) noexcept
  {
    const auto &tree = *scope.Tree;
    if (!*scope.Selection)
    {
      return {};
    }
    // Generated text isn't selected.
    auto *node = FragmentTextNode(tree, *item.GeneratingBox);
    auto *element = node ? node->ParentElementInComposedTree() : nullptr;
    const auto *elementStyle = element ? element->ExistingComputedStyle() : nullptr;
    if (!elementStyle)
    {
      return {};
    }
    const auto &[start, end] = **scope.Selection;
    auto [from, to] = FragmentHighlightRangeInNode(start, end, *node);
    if (from >= to && scope.SelectionStates
        && scope.SelectionStates->Of(*item.GeneratingBox) == FragmentSelectionState::Inside)
    {
      // It's in a control's shadow tree, which the boundary points aren't in.
      from = 0;
      to = std::numeric_limits<decltype(to)>::max();
    }
    auto selectionStart = FragmentTextOffset(tree, item, from, runLength, visibleStart, visibleEnd);
    auto selectionEnd = FragmentTextOffset(tree, item, to, runLength, visibleStart, visibleEnd);
    if (selectionStart >= selectionEnd)
    {
      return {};
    }
    FragmentSelection selection {MarkedText(selectionStart, selectionEnd, MarkedText::Type::Selection)};
    // Unselectable text keeps its colours.
    if (css::used::UserSelect(*elementStyle) == css::computed::UserSelect::None)
    {
      return selection;
    }
    selection.PseudoStyle = FragmentSelectionStyle(*element);
    auto &document = tree.GetDocument();
    auto options = document.StyleColorOptions(elementStyle);
    const auto &theme = RenderTheme::Singleton();
    auto focused = document.Selection().IsFocusedAndActive();
    auto colour = [&](css::PropertyId property)
    {
      if (!selection.PseudoStyle)
      {
        return focused ? theme.ActiveSelectionForegroundColor(options)
                       : theme.InactiveSelectionForegroundColor(options);
      }
      return selection.PseudoStyle->ColorResolvingCurrentColor(property);
    };
    selection.ForegroundColor = colour(css::PropertyId::Color);
    selection.EmphasisMarkColor = colour(css::PropertyId::TextEmphasisColor);
    auto background = selection.PseudoStyle
                        ? selection.PseudoStyle->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor)
                        : Colour {};
    selection.BackgroundColor = background.IsValid()
                                  ? theme.TransformSelectionBackgroundColor(background, options)
                                : focused ? theme.ActiveSelectionBackgroundColor(options)
                                          : theme.InactiveSelectionBackgroundColor(options);
    return selection;
  }

  FragmentHighlights CollectFragmentHighlights(const layout::BoxTree &tree,
                                               const layout::InlineFragment &item, uint32 runLength,
                                               uint32 visibleStart, uint32 visibleEnd) noexcept
  {
    FragmentHighlights highlights;
    auto &document = tree.GetDocument();
    auto *registry = document.HighlightRegistryIfExists();
    auto *node = FragmentTextNode(tree, *item.GeneratingBox);
    // The text's highlight pseudo-elements are its parent element's.
    auto *element = node ? node->ParentElementInComposedTree() : nullptr;
    const auto *elementStyle = element ? element->ExistingComputedStyle() : nullptr;
    if (!registry || !elementStyle)
    {
      return highlights;
    }
    auto clamped = [&](uint64 offset)
    {
      return FragmentTextOffset(tree, item, offset, runLength, visibleStart, visibleEnd);
    };
    for (const auto &name : registry->HighlightNames())
    {
      auto pseudoStyle = FragmentPseudoElementStyle(
        *element, css::PseudoElementRequest(css::PseudoElementType::Highlight, name));
      if (!pseudoStyle)
      {
        continue;
      }
      auto *highlight = registry->Get(name);
      auto hasText = false;
      for (const auto &highlightRange : highlight->HighlightRanges())
      {
        // One with no rendered content, or an invalid static range, is ignored; one in another tree, or
        // collapsed, covers none of the text.
        // @see https://drafts.csswg.org/css-highlight-api-1/#range-invalidation
        const auto &startPosition = highlightRange->StartPosition();
        const auto &endPosition = highlightRange->EndPosition();
        if (startPosition.IsNull() || endPosition.IsNull())
        {
          continue;
        }
        if (auto *staticRange = DynamicDowncast<dom::StaticRange>(highlightRange->Range());
            staticRange && !staticRange->IsValid())
        {
          continue;
        }
        auto [from, to] = FragmentHighlightRangeInNode(FragmentBoundaryPoint(startPosition),
                                                       FragmentBoundaryPoint(endPosition), *node);
        auto highlightStart = clamped(from);
        auto highlightEnd = clamped(to);
        if (highlightStart < highlightEnd)
        {
          // Subdividing them puts them in paint order: by priority, then by registration, so the most
          // recently registered of equal priority is on top.
          // @see https://drafts.csswg.org/css-highlight-api-1/#priorities
          highlights.Texts.emplace_back(highlightStart, highlightEnd, MarkedText::Type::Highlight, name,
                                        highlight->Priority());
          hasText = true;
        }
      }
      if (hasText)
      {
        highlights.HasDecoration |= !pseudoStyle->TextDecorationLineInEffect().IsNone();
        highlights.Styles.emplace_back(StringAtom(name), krys::move(pseudoStyle));
      }
    }
    return highlights;
  }
}
