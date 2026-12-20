#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Layout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayoutState.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingConstraints.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingContext.hpp"
#include "Krystal.Web/Layout/LayoutState.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBoxGeometry.hpp"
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

    /// @brief A box's used margins, borders and padding.
    struct BlockLayoutBoxEdges
    {
      BlockLayoutEdges Margin;
      BlockLayoutEdges Border;
      BlockLayoutEdges Padding;
    };

    /// @brief A box's margins, borders and padding in a containing block @p containingBlockWidth wide, which
    /// percentages of margins and padding refer to. Auto margins are 0.
    KRYS_NODISCARD BlockLayoutBoxEdges ResolveBlockLayoutBoxEdges(const css::ComputedStyle &style,
                                                                  LayoutUnit containingBlockWidth) noexcept
    {
      auto zoom = style.UsedZoomForLength();
      auto resolve = [&](const auto &value)
      {
        return css::ToUsedKeywordsAsZero<LayoutUnit>(value, containingBlockWidth, zoom);
      };
      return {{resolve(style.MarginTop()), resolve(style.MarginRight()), resolve(style.MarginBottom()),
               resolve(style.MarginLeft())},
              {css::ToUsed<LayoutUnit>(style.BorderTopWidth(), zoom),
               css::ToUsed<LayoutUnit>(style.BorderRightWidth(), zoom),
               css::ToUsed<LayoutUnit>(style.BorderBottomWidth(), zoom),
               css::ToUsed<LayoutUnit>(style.BorderLeftWidth(), zoom)},
              {resolve(style.PaddingTop()), resolve(style.PaddingRight()), resolve(style.PaddingBottom()),
               resolve(style.PaddingLeft())}};
    }

    /// @brief Gives the inline formatting context the margins, borders and padding of the inline boxes in
    /// @p container.
    void SetInlineBoxGeometries(LayoutState &layoutState, const ElementBox &container,
                                LayoutUnit containingBlockWidth) noexcept
    {
      for (auto *child = container.FirstChild(); child; child = child->NextSibling())
      {
        auto *inlineBox = DynamicDowncast<ElementBox>(*child);
        if (!inlineBox)
        {
          continue;
        }
        auto edges = ResolveBlockLayoutBoxEdges(inlineBox->Style(), containingBlockWidth);
        auto &geometry = layoutState.EnsureGeometryForBox(*inlineBox);
        geometry.SetHorizontalMargin({edges.Margin.Left, edges.Margin.Right});
        geometry.SetVerticalMargin({edges.Margin.Top, edges.Margin.Bottom});
        geometry.SetBorder(
          {{edges.Border.Left, edges.Border.Right}, {edges.Border.Top, edges.Border.Bottom}});
        geometry.SetPadding(
          {{edges.Padding.Left, edges.Padding.Right}, {edges.Padding.Top, edges.Padding.Bottom}});
        SetInlineBoxGeometries(layoutState, *inlineBox, containingBlockWidth);
      }
    }

    /// @brief A block container's inline content, laid out in lines.
    struct LaidOutInlineContent
    {
      List<LineFragment> Lines;

      /// @brief The bottom of the last line with content, from the top of the first.
      LayoutUnit Height;

      /// @brief Whether any line has content, rather than only collapsed white space.
      bool HasContent {false};
    };

    /// @brief Lays out @p container's inline content in lines @p width wide, with the inline formatting
    /// context. The fragments are offset by @p contentBoxOffset, the content box's position in the border
    /// box.
    KRYS_NODISCARD LaidOutInlineContent LayoutInlineContent(LayoutState &layoutState,
                                                            const ElementBox &container, LayoutUnit width,
                                                            LayoutSize contentBoxOffset) noexcept
    {
      SetInlineBoxGeometries(layoutState, container, width);
      // There are no floats yet, so the block formatting context the lines are in has none to avoid.
      const auto *blockFormattingContextRoot = &container;
      while (!blockFormattingContextRoot->EstablishesBlockFormattingContext())
      {
        blockFormattingContextRoot = &blockFormattingContextRoot->Parent();
      }
      auto placedFloats = CreateUnique<PlacedFloats>(*blockFormattingContextRoot);
      auto parentBlockLayoutState = BlockLayoutState {*placedFloats, {}};
      auto inlineFormattingContext = InlineFormattingContext {container, layoutState, parentBlockLayoutState};
      auto constraints =
        ConstraintsForInlineContent {ConstraintsForInFlowContent {HorizontalConstraints {0_lu, width}, 0_lu},
                                     0_lu, LayoutSize {width, 0_lu}};
      auto result = inlineFormattingContext.Layout(constraints);
      const auto &displayContent = result.DisplayContent;

      LaidOutInlineContent laidOut;
      for (const auto &line : displayContent.LineList)
      {
        LineFragment lineFragment;
        lineFragment.LineBoxRect = LayoutRect(line.LineBoxRect());
        lineFragment.LineBoxRect.Move(contentBoxOffset);
        laidOut.Lines.push_back(krys::move(lineFragment));
        if (line.HasContentfulInFlowBox())
        {
          laidOut.Height = LayoutUnit(line.LineBoxRect().MaxY());
          laidOut.HasContent = true;
        }
      }
      for (const auto &displayBox : displayContent.BoxList)
      {
        if (displayBox.IsRootInlineBox())
        {
          continue;
        }
        InlineFragment item;
        item.GeneratingBox = ShareCheckedPtr<const Box>(&displayBox.LayoutBox());
        item.Rect = LayoutRect(displayBox.VisualRectIgnoringBlockDirection());
        item.Rect.Move(contentBoxOffset);
        item.IsFirstForBox = displayBox.IsFirstForLayoutBox();
        item.IsLastForBox = displayBox.IsLastForLayoutBox();
        if (displayBox.IsText())
        {
          const auto &line = displayContent.LineList[displayBox.LineIndex()];
          const auto &text = displayBox.GetText();
          auto expansion = displayBox.GetExpansion();
          item.TextStart = text.Start();
          item.TextEnd = text.End();
          item.RenderedText = utf8_string(text.RenderedContent());
          item.TextLogicalLeft = displayBox.VisualRectIgnoringBlockDirection().X()
                                 - (line.LineBoxLeft() + line.ContentLogicalLeft());
          item.Expansion = expansion.HorizontalExpansion;
          item.ExpansionBehavior = expansion.Behavior;
          item.Direction = displayBox.BidiLevel() % 2 ? text::TextDirection::RTL : text::TextDirection::LTR;
        }
        laidOut.Lines[displayBox.LineIndex()].Items.push_back(krys::move(item));
      }
      return laidOut;
    }

    /// @brief Lays out a block box in a containing block @p containingBlockWidth wide, and
    /// @p containingBlockHeight high if that's definite.
    KRYS_NODISCARD LaidOutBlockBox LayoutBlockBox(LayoutState &layoutState, const ElementBox &box,
                                                  LayoutUnit containingBlockWidth,
                                                  Maybe<LayoutUnit> containingBlockHeight) noexcept
    {
      const auto &style = box.Style();
      auto [margin, border, padding] = ResolveBlockLayoutBoxEdges(style, containingBlockWidth);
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

      // The inline formatting context reads the geometry of its root and the boxes containing it.
      auto &geometry = layoutState.EnsureGeometryForBox(box);
      geometry.SetContentBoxWidth(width);
      geometry.SetHorizontalMargin({margin.Left, margin.Right});
      geometry.SetVerticalMargin({margin.Top, margin.Bottom});
      geometry.SetBorder({{border.Left, border.Right}, {border.Top, border.Bottom}});
      geometry.SetPadding({{padding.Left, padding.Right}, {padding.Top, padding.Bottom}});

      BoxFragment fragment;
      fragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
      // The bottom of the last child that margins don't collapse through, and the margins after it that
      // haven't been placed yet.
      auto contentHeight = 0_lu;
      auto pendingMargins = AdjoiningMargins {};
      auto atTop = true;
      if (auto *firstChild = box.FirstChild(); firstChild && !firstChild->IsBlockLevelBox())
      {
        // Inline content: margins collapse through it only if no line has content.
        auto inlineContent = LayoutInlineContent(
          layoutState, box, width, LayoutSize(border.Left + padding.Left, border.Top + padding.Top));
        fragment.Lines = krys::move(inlineContent.Lines);
        contentHeight = inlineContent.Height;
        atTop = !inlineContent.HasContent;
      }
      for (auto *child = box.FirstChild(); child && child->IsBlockLevelBox(); child = child->NextSibling())
      {
        auto laidOut = LayoutBlockBox(layoutState, Downcast<ElementBox>(*child), width, definiteHeight);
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
      geometry.SetContentBoxHeight(height);
      fragment.BorderBoxRect =
        LayoutRect(0_lu, 0_lu, width + horizontalBorderAndPadding, height + verticalBorderAndPadding);
      auto collapsesThrough = atTop && topAdjoinsChildren && verticalBorderAndPadding == 0 && height == 0;
      return LaidOutBlockBox {krys::move(fragment), margin, topMargins, bottomMargins, collapsesThrough};
    }
  }

  BoxFragment LayoutBoxTree(const BoxTree &tree, LayoutSize viewportSize) noexcept
  {
    const auto &root = tree.Root();
    // The formatting contexts don't lay out boxes inside them (floats, inline blocks) yet.
    auto layoutState = CreateUnique<LayoutState>(
      tree.GetDocument(), root, LayoutState::Type::Primary, [](auto &&...) {},
      [](auto &&...) { return 0_lu; }, [](auto &&...) { return 0_lu; }, [](auto &&...) {});
    layoutState->EnsureGeometryForBox(root).SetContentBoxSize(viewportSize);
    BoxFragment fragment;
    fragment.GeneratingBox = ShareCheckedPtr<const Box>(&root);
    fragment.BorderBoxRect = LayoutRect(LayoutPoint {}, viewportSize);
    for (auto *child = root.FirstChild(); child; child = child->NextSibling())
    {
      auto laidOut = LayoutBlockBox(*layoutState, Downcast<ElementBox>(*child), viewportSize.Width(),
                                    viewportSize.Height());
      const auto &rect = laidOut.Fragment.BorderBoxRect;
      laidOut.Fragment.BorderBoxRect =
        LayoutRect(laidOut.Margin.Left, laidOut.TopMargins.Collapsed(), rect.Width(), rect.Height());
      fragment.Children.push_back(krys::move(laidOut.Fragment));
    }
    return fragment;
  }
}
