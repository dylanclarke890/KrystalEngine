#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Block/KeptLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Flex/FlexAlignment.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"

namespace krys::web::layout
{
  namespace
  {
    /// @brief Whether the height @p style gives a box is its content's, or a length.
    KRYS_NODISCARD bool HasPlainHeight(const css::ComputedStyle &style) noexcept
    {
      const auto &height = style.LogicalHeight();
      const auto &minimum = style.LogicalMinHeight();
      const auto &maximum = style.LogicalMaxHeight();
      return (height.IsAuto() || height.TryFixed()) && (minimum.IsAuto() || minimum.TryFixed())
             && (maximum.IsNone() || maximum.TryFixed());
    }

    /// @brief Whether @p box itself, whatever's in it, is laid out by its height or by what else there is
    /// around it.
    KRYS_NODISCARD bool IsLaidOutByHeight(const ElementBox &box) noexcept
    {
      const auto &style = box.Style();
      if (!HasPlainHeight(style) || BlockLayoutIsOrthogonal(box) || box.IsScrollContainer()
          || style.AspectRatio().HasRatio() || box.IsMathBox() || box.IsFieldset() || box.IsTableBox()
          || box.IsInternalTableBox() || box.IsPositioned() || box.IsSizeContainmentBox()
          || css::computed::SpecifiesColumns(style) || box.IsGridFormattingContext())
      {
        return true;
      }
      if (box.IsFlexItem())
      {
        const auto &basis = style.FlexBasis();
        auto preferred = basis.TryPreferredSize();
        if (!basis.IsAuto() && !(preferred && preferred->TryFixed()))
        {
          return true;
        }
      }
      return box.IsFlexBox()
             && (style.FlexWrap() != css::computed::FlexWrap::NoWrap
                 || FlexGap(style.RowGap(), 0_lu, style) != FlexGap(style.RowGap(), 1'000_lu, style));
    }
  }

  bool BoxLayout::MayDependOnHeight(const ElementBox &box) const noexcept
  {
    const auto isItem = box.IsFlexItem() || box.IsGridItem();
    if (isItem && box.EnsureKeptLayout().MayDependOnHeight)
    {
      return *box.EnsureKeptLayout().MayDependOnHeight;
    }
    auto depends = IsLaidOutByHeight(box) || TextControlOf(_tree.GeneratingElement(box));
    for (const auto *child = box.FirstChild(); child && !depends; child = child->NextSibling())
    {
      const auto *element = DynamicDowncast<ElementBox>(*child);
      depends = element && MayDependOnHeight(*element);
    }
    if (isItem)
    {
      box.EnsureKeptLayout().MayDependOnHeight = depends;
    }
    return depends;
  }

  bool BoxLayout::KeepsItsLayout(const ElementBox &box) const noexcept
  {
    return (box.IsFlexItem() || box.IsGridItem()) && !_columns && !_measuredMulticol && !_lineClamp
           && !_textBoxTrim && !box.IsReplacedBox() && !_textControlPartHeights.contains(&box)
           && !MayDependOnHeight(box);
  }

  LaidOutBlockBox BoxLayout::LayoutBlockBox(const ElementBox &box, LayoutUnit containingBlockWidth,
                                            Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft,
                                            LayoutUnit top, PlacedFloats &placedFloats,
                                            Maybe<LayoutUnit> borderBoxWidthBesideFloats,
                                            Maybe<LayoutUnit> insetContentWidth,
                                            Maybe<LayoutUnit> insetContentHeight,
                                            Maybe<BlockLayoutEdges> borders) noexcept
  {
    auto layOut = [&]
    {
      return LayOutBlockBoxAfresh(box, containingBlockWidth, containingBlockHeight, contentLeft, top,
                                  placedFloats, borderBoxWidthBesideFloats, insetContentWidth,
                                  insetContentHeight, borders);
    };
    // Items' floats are their own, and their containers place them.
    const auto &style = box.Style();
    if (borders || borderBoxWidthBesideFloats || contentLeft || top || !style.LogicalHeight().IsAuto()
        || !style.LogicalMinHeight().IsAuto() || !style.LogicalMaxHeight().IsNone()
        || _trimmedTopMargins.contains(&box) || _trimmedGridItemMargins.contains(&box)
        || !KeepsItsLayout(box))
    {
      if (box.IsFlexItem() || box.IsGridItem())
      {
        box.EnsureKeptLayout().LaidOutItem = null;
        box.EnsureKeptLayout().StretchedItem = null;
      }
      return layOut();
    }
    const auto containerDisplay = box.Parent().Style().Display();
    const auto isFor = [&](const Maybe<KeptLayout::Item> &item)
    {
      return item && item->ContainingBlockWidth == containingBlockWidth
             && item->ContentWidth == insetContentWidth && item->ContainerDisplay == containerDisplay;
    };
    auto &kept = box.EnsureKeptLayout();
    if (isFor(kept.LaidOutItem)
        && (!insetContentHeight || *insetContentHeight == kept.LaidOutItem->LaidOut.ContentHeight))
    {
      return kept.LaidOutItem->LaidOut;
    }
    if (insetContentHeight && isFor(kept.StretchedItem) && *insetContentHeight == kept.StretchedHeight)
    {
      return kept.StretchedItem->LaidOut;
    }
    auto laidOut = layOut();
    if (insetContentHeight)
    {
      kept.StretchedItem.emplace(
        KeptLayout::Item {containingBlockWidth, insetContentWidth, containerDisplay, laidOut});
      kept.StretchedHeight = *insetContentHeight;
    }
    else if (laidOut.ContentHeight == laidOut.Fragment.ContentBoxRect.Height())
    {
      kept.LaidOutItem.emplace(
        KeptLayout::Item {containingBlockWidth, insetContentWidth, containerDisplay, laidOut});
    }
    else
    {
      kept.LaidOutItem = null;
    }
    return laidOut;
  }
}
