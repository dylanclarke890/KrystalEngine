#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Flex/FlexAlignment.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace krys::web::layout
{
  BoxLayout::ItemAsks BoxLayout::AskedOfColumns(const ElementBox &item, LayoutUnit areaWidth,
                                                LayoutSize viewportSize) noexcept
  {
    const auto leavesLast = SetForScope(_leavesLastFragments, true);
    EnterAlone(item, areaWidth, viewportSize);
    const auto sides = [&](LayoutUnit width)
    {
      const auto edges = GridItemEdges(item, width);
      return std::array {edges.Margin.Left,  edges.Margin.Right, edges.Border.Left,
                         edges.Border.Right, edges.Padding.Left, edges.Padding.Right};
    };
    return {BorderBoxIntrinsicWidths(item), sides(0_lu), sides(areaWidth)};
  }

  bool BoxLayout::SharesBaseline(const ElementBox &container, const ElementBox &item) noexcept
  {
    if (!container.IsFlexBox())
    {
      return IsAlignedByBaseline(container, item);
    }
    const auto position = FlexItemAlignment(container.Style(), item.Style()).Position();
    return position == css::used::SelfPosition::Baseline || position == css::used::SelfPosition::LastBaseline;
  }

  bool BoxLayout::IsSizedAsFlexRow(const ElementBox &container, const ElementBox &item) noexcept
  {
    const auto &style = item.Style();
    if (item.IsReplacedBox() || style.Display() == css::computed::Display::Table)
    {
      return false;
    }
    if (css::computed::IsColumnDirection(container.Style().FlexDirection()))
    {
      // Its height is its content's, whatever there is of it.
      return style.LogicalHeight().IsAuto() && style.LogicalMinHeight().IsAuto()
             && style.LogicalMaxHeight().IsNone() && style.FlexBasis().IsAuto();
    }
    return !SharesBaseline(container, item);
  }

  LayoutUnit BoxLayout::FlexRowHeightFor(const ElementBox &container, const ElementBox &item,
                                         LayoutUnit containerWidth, LayoutUnit width,
                                         PlacedFloats &floats) noexcept
  {
    const auto laidOut = LayoutBlockBox(
      item, {.ContainingBlockWidth = containerWidth, .ContentWidth = width, .OnlyMeasures = true}, floats);
    const auto edges = FlexItemEdges(item, containerWidth);
    const auto height = css::computed::IsColumnDirection(container.Style().FlexDirection())
                          ? std::max(0_lu, laidOut.ContentHeight) + edges.VerticalBorderAndPadding()
                          : laidOut.Fragment.BorderBoxRect.Height();
    return height + edges.Margin.Top + edges.Margin.Bottom;
  }

  LaidOutBlockBox BoxLayout::LayOutInFlexRow(const ElementBox &container, const ElementBox &item,
                                             const BoxFragment &lastFragment, const LayoutRect &area,
                                             const LayoutRect &contentBox, PlacedFloats &floats) noexcept
  {
    const auto &style = item.Style();
    const auto edges = FlexItemEdges(item, contentBox.Width());
    const auto borderAndPadding = edges.VerticalBorderAndPadding();
    const auto room = area.Height() - edges.Margin.Top - edges.Margin.Bottom;
    const auto topIsAuto = BlockLayoutMargin(item, LogicalBoxSide::BlockStart).IsAuto();
    const auto bottomIsAuto = BlockLayoutMargin(item, LogicalBoxSide::BlockEnd).IsAuto();
    const auto isColumn = css::computed::IsColumnDirection(container.Style().FlexDirection());
    const auto alignment = FlexItemAlignment(container.Style(), style);
    auto height = Maybe<LayoutUnit> {};
    if (isColumn)
    {
      height = room - borderAndPadding;
    }
    else if (alignment.Position() == css::used::SelfPosition::Stretch && style.LogicalHeight().IsAuto()
             && !topIsAuto && !bottomIsAuto)
    {
      const auto limit = [&](const auto &size)
      {
        return BlockLayoutSizeLessScrollbars(size, null, borderAndPadding, 0_lu, style);
      };
      height = BlockLayoutClamp(std::max(0_lu, room - borderAndPadding), limit(style.LogicalMinHeight()),
                                limit(style.LogicalMaxHeight()));
    }
    auto laidOut = LayoutBlockBox(
      item,
      {.ContainingBlockWidth = contentBox.Width(), .ContentWidth = area.Width(), .ContentHeight = height},
      floats);
    // Along its row, it is where it was.
    auto offset = 0_lu;
    const auto available = room - laidOut.Fragment.BorderBoxRect.Height();
    if (!isColumn && (topIsAuto || bottomIsAuto))
    {
      const auto space = std::max(0_lu, available);
      offset = topIsAuto && bottomIsAuto ? space / 2 : topIsAuto ? space : 0_lu;
    }
    else if (!isColumn)
    {
      const auto isSafe = available < 0 && alignment.Overflow() == css::used::OverflowAlignment::Safe;
      offset = FlexItemAlignmentOffset(available,
                                       isSafe ? css::used::SelfPosition::Start : alignment.Position(), false);
    }
    const auto location =
      LayoutPoint(contentBox.X() + area.X(), contentBox.Y() + area.Y() + edges.Margin.Top + offset);
    auto &geometry = _layoutState->EnsureGeometryForBox(item);
    geometry.SetTopLeft(location);
    geometry.SetHorizontalMargin({lastFragment.Margin.Left(), lastFragment.Margin.Right()});
    geometry.SetVerticalMargin({edges.Margin.Top, edges.Margin.Bottom});
    laidOut.Fragment.BorderBoxRect.SetLocation(location);
    return laidOut;
  }

  Maybe<BoxLayout::RowLayout> BoxLayout::LayOutRowAlone(const ElementBox &item,
                                                        const CachedLayout::RowPlace &place,
                                                        BoxFragment &containerFragment,
                                                        BoxFragment &itemFragment, LayoutSize viewportSize,
                                                        bool mayChangeHeight) noexcept
  {
    const auto &container = item.Parent();
    const auto contentWidth = containerFragment.ContentBoxRect.Width();
    EnterAlone(item, contentWidth, viewportSize);
    const auto isFlex = container.IsFlexBox();
    auto floats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(container));

    struct RowItem
    {
      const ElementBox *Box;
      BoxFragment *Fragment;
      LayoutRect Area;
    };

    List<RowItem> items {{&item, &itemFragment, place.Area}};
    for (auto &child : containerFragment.Children)
    {
      if (&child == &itemFragment)
      {
        continue;
      }
      const auto &box = Downcast<ElementBox>(*child.GeneratingBox);
      const auto *cached = box.ExistingCachedLayout();
      if (!cached || !cached->PlaceInRow)
      {
        return null;
      }
      if (cached->PlaceInRow->Row == place.Row)
      {
        // Another that holds more than its flow is left alone, so the row must stay as high.
        mayChangeHeight =
          mayChangeHeight && child.HoldsOnlyFlow && !child.SVG && !painting::IsLayerFragment(child);
        items.push_back({&box, &child, cached->PlaceInRow->Area});
      }
    }
    auto result = RowLayout {};
    for (const auto &[box, fragment, area] : items)
    {
      if (!CachesLayout(*box) || WidthsMayDependOnHeight(*box)
          || (isFlex ? !IsSizedAsFlexRow(container, *box) : IsAlignedByBaseline(container, *box)))
      {
        return null;
      }
      if (isFlex)
      {
        const auto leavesLast = SetForScope(_leavesLastFragments, true);
        result.Height =
          std::max(result.Height, FlexRowHeightFor(container, *box, contentWidth, area.Width(), floats));
        continue;
      }
      const auto leavesLast = SetForScope(_leavesLastFragments, true);
      const auto laidOut = LayOutGridItem(container, *box, area.Width(), null, floats, true);
      const auto margin = GridItemEdges(*box, area.Width()).Margin;
      result.Height =
        std::max(result.Height, laidOut.Fragment.BorderBoxRect.Height() + margin.Top + margin.Bottom);
    }
    if (!mayChangeHeight && result.Height != place.Area.Height())
    {
      return null;
    }
    for (const auto &[box, fragment, lastArea] : items)
    {
      auto area = lastArea;
      area.SetHeight(result.Height);
      auto laidOut =
        isFlex ? LayOutInFlexRow(container, *box, *fragment, area, containerFragment.ContentBoxRect, floats)
               : LayOutGridItem(container, *box, area.Width(), area.Height(), floats);
      if (!isFlex)
      {
        (void)PlaceGridItem(container, *box, laidOut, GridItemEdges(*box, area.Width()).Margin, area,
                            containerFragment.ContentBoxRect.Location(), contentWidth, {}, {});
      }
      RecordMargins(laidOut.Fragment);
      ConvertBlockLayoutFragmentToPhysical(laidOut.Fragment, container.Style().GetWritingMode());
      painting::RecordPaintedBounds(laidOut.Fragment);
      const auto &placed = laidOut.Fragment;
      if (box == &item && (!placed.HoldsOnlyFlow || placed.SVG || painting::IsLayerFragment(placed)))
      {
        // Nothing has been taken from the others yet.
        return null;
      }
      box->EnsureCachedLayout().PlaceInRow = CachedLayout::RowPlace {place.Row, area};
      result.Items.push_back({fragment, krys::move(laidOut.Fragment)});
      if (result.Height == lastArea.Height())
      {
        // The others are as they were.
        break;
      }
    }
    return result;
  }
}
