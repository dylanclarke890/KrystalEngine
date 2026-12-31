#include "Krystal.Web/BoxLayout/Block/BoxSizing.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/FormattingContext.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"

#include <algorithm>

namespace krys::web::layout
{
  void SolveBlockLayoutInlineMargins(const Box &box, BlockLayoutEdges &margin,
                                     LayoutUnit containingBlockWidth, LayoutUnit borderBoxWidth) noexcept
  {
    auto leftIsAuto = BlockLayoutMargin(box, LogicalBoxSide::LogicalLeft).IsAuto();
    auto rightIsAuto = BlockLayoutMargin(box, LogicalBoxSide::LogicalRight).IsAuto();
    auto remaining = containingBlockWidth - margin.Left - borderBoxWidth - margin.Right;
    if (remaining > 0 && !leftIsAuto && !rightIsAuto && !box.IsInitialContainingBlock())
    {
      switch (FormattingContext::ContainingBlock(box).Style().TextAlign())
      {
        case css::computed::TextAlign::WebKitCenter:
          margin.Left += remaining / 2;
          margin.Right += remaining - remaining / 2;
          return;
        case css::computed::TextAlign::WebKitLeft:  margin.Right += remaining; return;
        case css::computed::TextAlign::WebKitRight: margin.Left += remaining; return;
        default:                                    break;
      }
    }
    // The initial containing block's direction is the root element's.
    if (remaining != 0 && !box.IsInitialContainingBlock()
        && !(Is<InitialContainingBlock>(box.Parent()) ? box : FormattingContext::ContainingBlock(box))
              .Style()
              .GetWritingMode()
              .IsBidiLTR()
        && (remaining < 0 || !(leftIsAuto || rightIsAuto)))
    {
      margin.Left += remaining;
    }
    else if (remaining > 0)
    {
      if (leftIsAuto && rightIsAuto)
      {
        margin.Left = remaining / 2;
        margin.Right = remaining - margin.Left;
      }
      else if (leftIsAuto)
      {
        margin.Left = remaining;
      }
      else if (rightIsAuto)
      {
        margin.Right = remaining;
      }
    }
  }

  LayoutUnit BlockLayoutClamp(LayoutUnit size, Maybe<LayoutUnit> minimum, Maybe<LayoutUnit> maximum) noexcept
  {
    if (maximum)
    {
      size = std::min(size, *maximum);
    }
    if (minimum)
    {
      size = std::max(size, *minimum);
    }
    return size;
  }

  Maybe<LayoutUnit> BlockLayoutNonNegative(Maybe<LayoutUnit> size) noexcept
  {
    return size ? Maybe<LayoutUnit>(std::max(0_lu, *size)) : null;
  }

  Maybe<BlockLayoutAspectRatio> BlockLayoutAspectRatioOf(const ElementBox &box,
                                                         const BlockLayoutBoxEdges &edges) noexcept
  {
    const auto &style = box.Style();
    if (!style.AspectRatio().HasRatio() || box.IsReplacedBox() || box.IsTableCell()
        || box.IsInitialContainingBlock())
    {
      return null;
    }
    return BlockLayoutAspectRatio {
      style.LogicalAspectRatio(),
      edges.Border.Left + edges.Padding.Left + edges.Padding.Right + edges.Border.Right,
      edges.Border.Top + edges.Padding.Top + edges.Padding.Bottom + edges.Border.Bottom,
      style.BoxSizingForAspectRatio() == css::computed::BoxSizing::BorderBox
        && style.AspectRatio().IsRatio()};
  }

  BlockLayoutSizeLimits ConstrainLimitsByAspectRatio(BlockLayoutSizeLimits limits,
                                                     BlockLayoutSizeLimits transferred, LayoutUnit size,
                                                     bool isAutomatic, bool sizeIsSpecified,
                                                     bool minIsSpecified, bool maxIsSpecified) noexcept
  {
    auto &[minimum, maximum] = limits;
    if (isAutomatic)
    {
      if (sizeIsSpecified)
      {
        minimum = std::min(minimum, size);
      }
      minimum = std::min(minimum, maximum);
    }
    if (sizeIsSpecified)
    {
      return limits;
    }
    if (!maxIsSpecified && transferred.Maximum != LayoutUnit::Max())
    {
      auto transferredMaximum = transferred.Maximum;
      if (minIsSpecified && !isAutomatic)
      {
        transferredMaximum = std::max(transferredMaximum, minimum);
      }
      maximum = std::min(maximum, transferredMaximum);
    }
    if (!minIsSpecified && transferred.Minimum > 0)
    {
      auto transferredMinimum = transferred.Minimum;
      if (maxIsSpecified)
      {
        transferredMinimum = std::min(transferredMinimum, maximum);
      }
      minimum = std::max(minimum, transferredMinimum);
    }
    return limits;
  }

  BlockLayoutSizeLimits TransferredAspectRatioLimits(const BlockLayoutAspectRatio &ratio,
                                                     Maybe<LayoutUnit> otherMinimum,
                                                     Maybe<LayoutUnit> otherMaximum,
                                                     LayoutUnit otherBorderAndPadding, bool toWidth) noexcept
  {
    auto limits = BlockLayoutSizeLimits {};
    auto transfer = [&](LayoutUnit size)
    {
      return toWidth ? ratio.WidthFor(size) : ratio.HeightFor(size);
    };
    auto minimum = otherMinimum ? *otherMinimum + otherBorderAndPadding : 0_lu;
    if (otherMinimum && minimum > 0)
    {
      limits.Minimum = transfer(minimum);
    }
    if (otherMaximum)
    {
      // A height's max is never below its min, as the render tree has it.
      auto maximum = *otherMaximum + otherBorderAndPadding;
      limits.Maximum = std::max(transfer(toWidth ? std::max(maximum, minimum) : maximum), limits.Minimum);
    }
    return limits;
  }

  LayoutUnit BlockLayoutScrollbarThickness(const css::ComputedStyle &style) noexcept
  {
    return LayoutUnit(ScrollbarTheme::Theme().ScrollbarThickness(
      css::ToPlatform<css::computed::ScrollbarWidth> {}(style.ScrollbarWidth()),
      OverlayScrollbarSizeRelevancy::IgnoreOverlayScrollbarSize));
  }

  BlockLayoutBoxEdges ResolveBlockLayoutBoxEdges(const css::ComputedStyle &style,
                                                 LayoutUnit containingBlockWidth,
                                                 WritingMode flowWritingMode) noexcept
  {
    auto zoom = style.UsedZoomForLength();
    auto resolve = [&](const auto &value)
    {
      return css::ToUsedKeywordsAsZero<LayoutUnit>(value, containingBlockWidth, zoom);
    };
    auto writingMode = style.GetWritingMode();
    return {BlockLayoutLogicalEdges({resolve(style.MarginTop()), resolve(style.MarginRight()),
                                     resolve(style.MarginBottom()), resolve(style.MarginLeft())},
                                    flowWritingMode),
            BlockLayoutLogicalEdges({css::ToUsed<LayoutUnit>(style.BorderTopWidth(), zoom),
                                     css::ToUsed<LayoutUnit>(style.BorderRightWidth(), zoom),
                                     css::ToUsed<LayoutUnit>(style.BorderBottomWidth(), zoom),
                                     css::ToUsed<LayoutUnit>(style.BorderLeftWidth(), zoom)},
                                    writingMode),
            BlockLayoutLogicalEdges({resolve(style.PaddingTop()), resolve(style.PaddingRight()),
                                     resolve(style.PaddingBottom()), resolve(style.PaddingLeft())},
                                    writingMode)};
  }

  bool BlockLayoutEdgesDependOnWidth(const css::ComputedStyle &style) noexcept
  {
    const auto dependOnWidth = [](const auto &...edges)
    {
      return (edges.IsPercentOrCalculated() || ...);
    };
    return dependOnWidth(style.MarginTop(), style.MarginRight(), style.MarginBottom(), style.MarginLeft(),
                         style.PaddingTop(), style.PaddingRight(), style.PaddingBottom(),
                         style.PaddingLeft());
  }

  BlockLayoutBoxEdges ResolveBlockLayoutBoxEdges(const Box &box, LayoutUnit containingBlockWidth) noexcept
  {
    const auto flowWritingMode = BlockLayoutFlowWritingMode(box);
    const auto *element = DynamicDowncast<ElementBox>(box);
    auto *cached = element ? element->ExistingCachedLayout() : nullptr;
    if (element && !cached && (box.IsFlexItem() || box.IsGridItem() || box.IsTableCell()))
    {
      cached = &element->EnsureCachedLayout();
    }
    if (!cached)
    {
      return ResolveBlockLayoutBoxEdges(box.Style(), containingBlockWidth, flowWritingMode);
    }
    auto &known = cached->Edges;
    for (const auto &item : known)
    {
      if (item.ContainingBlockWidth.value_or(containingBlockWidth) == containingBlockWidth
          && item.FlowWritingMode == flowWritingMode)
      {
        return item.Edges;
      }
    }
    if (known.size() == 2)
    {
      known.erase(known.begin());
    }
    const auto dependsOnWidth = BlockLayoutEdgesDependOnWidth(box.Style());
    return known
      .emplace_back(dependsOnWidth ? Maybe<LayoutUnit>(containingBlockWidth) : null, flowWritingMode,
                    ResolveBlockLayoutBoxEdges(box.Style(), containingBlockWidth, flowWritingMode))
      .Edges;
  }

  void SetBlockLayoutGeometryEdges(BoxGeometry &geometry, const BlockLayoutBoxEdges &edges) noexcept
  {
    geometry.SetHorizontalMargin({edges.Margin.Left, edges.Margin.Right});
    geometry.SetVerticalMargin({edges.Margin.Top, edges.Margin.Bottom});
    geometry.SetBorder({{edges.Border.Left, edges.Border.Right}, {edges.Border.Top, edges.Border.Bottom}});
    geometry.SetPadding(
      {{edges.Padding.Left, edges.Padding.Right}, {edges.Padding.Top, edges.Padding.Bottom}});
  }
}
