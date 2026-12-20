#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include <algorithm>

namespace krys::web::layout
{
  namespace
  {
    struct BlockLayoutEdges
    {
      LayoutUnit Top;
      LayoutUnit Right;
      LayoutUnit Bottom;
      LayoutUnit Left;
    };

    /// @brief A block box's fragment, still to be positioned by its parent, and the margins it was laid out
    /// with.
    struct LaidOutBlockBox
    {
      BoxFragment Fragment;
      BlockLayoutEdges Margin;
    };

    /// @brief The content-box size a sizing property gives, or nothing if it's a keyword or a percentage of
    /// an indefinite size.
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit> BlockLayoutContentSize(const TSize &size, Maybe<LayoutUnit> basis,
                                                            LayoutUnit borderAndPadding,
                                                            const css::ComputedStyle &style) noexcept
    {
      auto lengthPercentage = size.TryLengthPercentage();
      if (!lengthPercentage || (lengthPercentage->IsPercentOrCalculated() && !basis))
      {
        return {};
      }
      auto used = css::ToUsed<LayoutUnit>(*lengthPercentage, basis.value_or(0_lu), style.UsedZoomForLength());
      if (style.BoxSizing() == css::computed::BoxSizing::BorderBox)
      {
        used = std::max(0_lu, used - borderAndPadding);
      }
      return used;
    }

    KRYS_NODISCARD LayoutUnit BlockLayoutClamp(LayoutUnit size, Maybe<LayoutUnit> minimum,
                                               Maybe<LayoutUnit> maximum) noexcept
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

    /// @brief Lays out a block box in a containing block @p containingBlockWidth wide, and
    /// @p containingBlockHeight high if that's definite.
    KRYS_NODISCARD LaidOutBlockBox LayoutBlockBox(const ElementBox &box, LayoutUnit containingBlockWidth,
                                                  Maybe<LayoutUnit> containingBlockHeight) noexcept
    {
      const auto &style = box.Style();
      auto zoom = style.UsedZoomForLength();
      auto resolve = [&](const auto &value)
      {
        return css::ToUsedKeywordsAsZero<LayoutUnit>(value, containingBlockWidth, zoom);
      };

      auto border = BlockLayoutEdges {css::ToUsed<LayoutUnit>(style.BorderTopWidth(), zoom),
                                      css::ToUsed<LayoutUnit>(style.BorderRightWidth(), zoom),
                                      css::ToUsed<LayoutUnit>(style.BorderBottomWidth(), zoom),
                                      css::ToUsed<LayoutUnit>(style.BorderLeftWidth(), zoom)};
      auto padding = BlockLayoutEdges {resolve(style.PaddingTop()), resolve(style.PaddingRight()),
                                       resolve(style.PaddingBottom()), resolve(style.PaddingLeft())};
      // Percentages of margins and padding refer to the containing block's width, and auto margins start as
      // 0.
      auto margin = BlockLayoutEdges {resolve(style.MarginTop()), resolve(style.MarginRight()),
                                      resolve(style.MarginBottom()), resolve(style.MarginLeft())};
      auto horizontalBorderAndPadding = border.Left + padding.Left + padding.Right + border.Right;
      auto verticalBorderAndPadding = border.Top + padding.Top + padding.Bottom + border.Bottom;

      // Width: the specified one, or else what's left of the containing block, then clamped by min and max.
      auto width =
        BlockLayoutContentSize(style.Width(), containingBlockWidth, horizontalBorderAndPadding, style)
          .value_or(
            std::max(0_lu, containingBlockWidth - margin.Left - margin.Right - horizontalBorderAndPadding));
      width = BlockLayoutClamp(
        width,
        BlockLayoutContentSize(style.MinWidth(), containingBlockWidth, horizontalBorderAndPadding, style),
        BlockLayoutContentSize(style.MaxWidth(), containingBlockWidth, horizontalBorderAndPadding, style));

      // Auto margins take what's left: shared if both are auto. Over-constrained, the right margin gives way,
      // which doesn't move the box.
      if (auto remaining =
            containingBlockWidth - margin.Left - horizontalBorderAndPadding - width - margin.Right;
          remaining > 0)
      {
        auto leftIsAuto = style.MarginLeft().IsAuto();
        auto rightIsAuto = style.MarginRight().IsAuto();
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

      // Height: the specified one if it resolves, which children's percentages resolve against too; or else
      // the children's.
      auto minHeight =
        BlockLayoutContentSize(style.MinHeight(), containingBlockHeight, verticalBorderAndPadding, style);
      auto maxHeight =
        BlockLayoutContentSize(style.MaxHeight(), containingBlockHeight, verticalBorderAndPadding, style);
      auto definiteHeight =
        BlockLayoutContentSize(style.Height(), containingBlockHeight, verticalBorderAndPadding, style);
      if (definiteHeight)
      {
        definiteHeight = BlockLayoutClamp(*definiteHeight, minHeight, maxHeight);
      }

      BoxFragment fragment;
      fragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
      auto contentHeight = 0_lu;
      for (auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        auto laidOut = LayoutBlockBox(Downcast<ElementBox>(*child), width, definiteHeight);
        const auto &rect = laidOut.Fragment.BorderBoxRect;
        laidOut.Fragment.BorderBoxRect = LayoutRect(
          border.Left + padding.Left + laidOut.Margin.Left,
          border.Top + padding.Top + contentHeight + laidOut.Margin.Top, rect.Width(), rect.Height());
        contentHeight += laidOut.Margin.Top + rect.Height() + laidOut.Margin.Bottom;
        fragment.Children.push_back(krys::move(laidOut.Fragment));
      }

      auto height = definiteHeight ? *definiteHeight : BlockLayoutClamp(contentHeight, minHeight, maxHeight);
      fragment.BorderBoxRect =
        LayoutRect(0_lu, 0_lu, width + horizontalBorderAndPadding, height + verticalBorderAndPadding);
      return LaidOutBlockBox {krys::move(fragment), margin};
    }
  }

  BoxFragment LayoutBoxTree(const BoxTree &tree, LayoutSize viewportSize) noexcept
  {
    const auto &root = tree.Root();
    BoxFragment fragment;
    fragment.GeneratingBox = ShareCheckedPtr<const Box>(&root);
    fragment.BorderBoxRect = LayoutRect(LayoutPoint {}, viewportSize);
    for (auto *child = root.FirstChild(); child; child = child->NextSibling())
    {
      auto laidOut =
        LayoutBlockBox(Downcast<ElementBox>(*child), viewportSize.Width(), viewportSize.Height());
      const auto &rect = laidOut.Fragment.BorderBoxRect;
      laidOut.Fragment.BorderBoxRect =
        LayoutRect(laidOut.Margin.Left, laidOut.Margin.Top, rect.Width(), rect.Height());
      fragment.Children.push_back(krys::move(laidOut.Fragment));
    }
    return fragment;
  }
}
