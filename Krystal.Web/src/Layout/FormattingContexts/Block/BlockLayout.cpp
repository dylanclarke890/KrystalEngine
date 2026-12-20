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

    /// @brief A set of adjoining margins, which collapse into one: the largest positive margin plus the most
    /// negative one.
    /// @see https://www.w3.org/TR/CSS2/box.html#collapsing-margins
    struct AdjoiningMargins
    {
      LayoutUnit Positive;
      LayoutUnit Negative;

      void Add(LayoutUnit margin) noexcept
      {
        Positive = std::max(Positive, margin);
        Negative = std::min(Negative, margin);
      }

      void Add(const AdjoiningMargins &margins) noexcept
      {
        Add(margins.Positive);
        Add(margins.Negative);
      }

      KRYS_NODISCARD LayoutUnit Collapsed() const noexcept
      {
        return Positive + Negative;
      }
    };

    /// @brief A block box's fragment, still to be positioned by its parent, with the margins it was laid out
    /// with.
    struct LaidOutBlockBox
    {
      BoxFragment Fragment;
      BlockLayoutEdges Margin;

      /// @brief The margins adjoining the box's top border edge: its own top margin, and those of the
      /// descendants it collapses with.
      AdjoiningMargins TopMargins;

      /// @brief The same for its bottom border edge.
      AdjoiningMargins BottomMargins;

      /// @brief Whether its top and bottom margins adjoin, so that its margins collapse through it.
      bool CollapsesThrough {false};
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

      // Margins collapse with the box's children's unless border or padding separates them, or the box
      // establishes a block formatting context; at the bottom, only if its height is auto.
      auto establishesBlockFormattingContext = box.IsDocumentBox()
                                               || style.Display() == css::computed::Display::FlowRoot
                                               || box.EstablishesBlockFormattingContext();
      auto topAdjoinsChildren = !establishesBlockFormattingContext && border.Top == 0 && padding.Top == 0;
      auto bottomAdjoinsChildren = !establishesBlockFormattingContext && border.Bottom == 0
                                   && padding.Bottom == 0 && style.Height().IsAuto();
      auto topMargins = AdjoiningMargins {};
      topMargins.Add(margin.Top);
      auto bottomMargins = AdjoiningMargins {};
      bottomMargins.Add(margin.Bottom);

      BoxFragment fragment;
      fragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
      // The bottom of the last child that margins don't collapse through, and the margins after it that
      // haven't been placed yet.
      auto contentHeight = 0_lu;
      auto pendingMargins = AdjoiningMargins {};
      auto atTop = true;
      for (auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        auto laidOut = LayoutBlockBox(Downcast<ElementBox>(*child), width, definiteHeight);
        auto childTopMargins = pendingMargins;
        childTopMargins.Add(laidOut.TopMargins);
        // A child whose margins collapse with this box's top margin is at the top of its content box, and
        // otherwise its margins are placed after the content so far.
        auto childTop = atTop && topAdjoinsChildren ? 0_lu : contentHeight + childTopMargins.Collapsed();
        const auto &rect = laidOut.Fragment.BorderBoxRect;
        if (laidOut.CollapsesThrough)
        {
          pendingMargins = childTopMargins;
          pendingMargins.Add(laidOut.BottomMargins);
        }
        else
        {
          if (atTop && topAdjoinsChildren)
          {
            topMargins.Add(childTopMargins);
          }
          contentHeight = childTop + rect.Height();
          pendingMargins = laidOut.BottomMargins;
          atTop = false;
        }
        laidOut.Fragment.BorderBoxRect =
          LayoutRect(border.Left + padding.Left + laidOut.Margin.Left, border.Top + padding.Top + childTop,
                     rect.Width(), rect.Height());
        fragment.Children.push_back(krys::move(laidOut.Fragment));
      }

      // Margins of children that collapse through join the top margin if nothing comes after them, and the
      // last margins join the bottom margin, or else end the content.
      if (atTop && topAdjoinsChildren)
      {
        topMargins.Add(pendingMargins);
        pendingMargins = {};
      }
      if (bottomAdjoinsChildren)
      {
        bottomMargins.Add(pendingMargins);
      }
      else
      {
        contentHeight = std::max(0_lu, contentHeight + pendingMargins.Collapsed());
      }

      auto height = definiteHeight ? *definiteHeight : BlockLayoutClamp(contentHeight, minHeight, maxHeight);
      fragment.BorderBoxRect =
        LayoutRect(0_lu, 0_lu, width + horizontalBorderAndPadding, height + verticalBorderAndPadding);
      auto collapsesThrough = atTop && topAdjoinsChildren && verticalBorderAndPadding == 0 && height == 0;
      return LaidOutBlockBox {krys::move(fragment), margin, topMargins, bottomMargins, collapsesThrough};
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
        LayoutRect(laidOut.Margin.Left, laidOut.TopMargins.Collapsed(), rect.Width(), rect.Height());
      fragment.Children.push_back(krys::move(laidOut.Fragment));
    }
    return fragment;
  }
}
