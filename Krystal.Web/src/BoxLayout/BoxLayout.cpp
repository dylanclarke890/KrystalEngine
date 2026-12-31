#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/Layout/Integration/LayoutIntegrationFormattingContextLayout.hpp"

namespace krys::web::layout
{
  BoxLayout::BoxLayout(const BoxTree &tree, const InitialContainingBlock &root,
                       LayoutState::Type type) noexcept
      : _tree(tree)
  {
    _layoutState = CreateUnique<LayoutState>(
      tree.GetDocument(), root, type,
      [this](const ElementBox &box, Maybe<LayoutUnit> widthConstraint, Maybe<LayoutUnit>, LayoutState &)
      {
        LayoutBoxInInlineContent(box, widthConstraint);
        SetInlineContentEdgeOrder(_layoutState->EnsureGeometryForBox(box), box);
      },
      [this](const ElementBox &box, layout_integration::LogicalWidthType type)
      {
        auto widths = BorderBoxIntrinsicWidths(box);
        return type == layout_integration::LogicalWidthType::MinContent
                   || type == layout_integration::LogicalWidthType::PreferredMinimum
                 ? widths.Minimum
                 : widths.Maximum;
      },
      [](const ElementBox &, layout_integration::LogicalHeightType) { return 0_lu; },
      [this](const ElementBox &block, LayoutPoint lineTopLeft, InlineLayoutState &inlineLayoutState,
             LayoutState &) { LayoutBlockInInlineContent(block, lineTopLeft, inlineLayoutState); });
  }

  void BoxLayout::ReserveTables() noexcept
  {
    auto sizes = _tree.TableSizes();
    if (!sizes.front())
    {
      // About half of the nodes are elements, all of which are in the first.
      sizes.front() = static_cast<uint32>(_tree.NodeCount() / 2);
    }
    ForEachTable([&](auto &table, size_t index) { table.reserve(sizes[index]); });
  }

  void BoxLayout::NoteTableSizes() noexcept
  {
    auto sizes = LayoutTableSizes {};
    ForEachTable([&](const auto &table, size_t index) { sizes[index] = static_cast<uint32>(table.size()); });
    _tree.SetTableSizes(sizes);
  }

  void BoxLayout::SetTextChunkStarts(const ElementBox &container, TextChunkStarts starts) noexcept
  {
    _layoutState->GetInlineContentCache(container).SetTextChunkStarts(krys::move(starts));
  }

  LayoutUnit BoxLayout::MaxContentWidth(const ElementBox &box) noexcept
  {
    return BorderBoxIntrinsicWidths(box).Maximum;
  }

  BoxFragment BoxLayout::Layout(const InitialContainingBlock &root, LayoutSize size,
                                LayoutSize viewportSize) noexcept
  {
    // It's in the root element's writing mode.
    const auto *rootElement = root.FirstChild();
    auto writingMode = rootElement ? rootElement->Style().GetWritingMode() : WritingMode {};
    auto physicalSize = size;
    if (writingMode.IsVertical())
    {
      size = size.TransposedSize();
      viewportSize = viewportSize.TransposedSize();
    }
    _rootWritingMode = writingMode;
    _viewportWidth = viewportSize.Width();
    _viewportHeight = viewportSize.Height();
    auto &rootGeometry = _layoutState->EnsureGeometryForBox(root);
    rootGeometry.SetContentBoxSize(size);
    auto placedFloats = CreateBlockLayoutFloats(root);
    BoxFragment fragment;
    fragment.GeneratingBox = ShareCheckedPtr<const Box>(&root);
    fragment.BorderBoxRect = LayoutRect(LayoutPoint {}, size);
    auto rootBottom = 0_lu;
    for (auto *child = root.FirstChild(); child; child = child->NextSibling())
    {
      const auto &childBox = Downcast<ElementBox>(*child);
      // What's in the top layer is placed once the page is laid out, below it if its insets are auto: its box
      // is the root element's sibling.
      if (childBox.IsOutOfFlowPositioned() && !childBox.IsDocumentBox())
      {
        BoxFragment placeholder;
        placeholder.GeneratingBox = ShareCheckedPtr<const Box>(&childBox);
        if (!fragment.Children.empty())
        {
          placeholder.BorderBoxRect.SetY(rootBottom);
        }
        fragment.Children.push_back(krys::move(placeholder));
        continue;
      }
      // The root element's margins don't collapse.
      auto top = ResolveBlockLayoutBoxEdges(childBox, size.Width()).Margin.Top;
      auto laidOut = LayoutBlockBox(
        childBox, {.ContainingBlockWidth = size.Width(), .ContainingBlockHeight = size.Height(), .Top = top},
        placedFloats);
      if (childBox.Style().UsedFloat() == css::computed::Float::Right)
      {
        auto margin = ResolveBlockLayoutBoxEdges(childBox, size.Width()).Margin;
        auto &rect = laidOut.Fragment.BorderBoxRect;
        rect.SetX(size.Width() - margin.Right - rect.Width());
      }
      laidOut.Fragment.BorderBoxRect.Move(RelativePositionOffset(childBox, size.Width(), size.Height()));
      rootBottom = laidOut.Fragment.BorderBoxRect.MaxY()
                   + ResolveBlockLayoutBoxEdges(childBox, size.Width()).Margin.Bottom;
      fragment.Children.push_back(krys::move(laidOut.Fragment));
    }
    // What's in those is only in the fragments now, which would be copied if they had it too.
    _cachedByHeight.clear();
    ReleaseCachedContent(fragment);
    PlaceOutOfFlowBoxes(root, fragment, LayoutRect(LayoutPoint {}, size));
    ReleaseCachedContent(fragment);
    RecordMargins(fragment);
    // The document scrolls as far as its content reaches from the viewport.
    fragment.ScrollableOverflow = ScrollableOverflowRect(root, fragment, {}, 0_lu);
    fragment.BorderBoxRect = LayoutRect(LayoutPoint {}, physicalSize);
    ConvertBlockLayoutFragmentToPhysical(fragment, writingMode);
    return fragment;
  }
}
