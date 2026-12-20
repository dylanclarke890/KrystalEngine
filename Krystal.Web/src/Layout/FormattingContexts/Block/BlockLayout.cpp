#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Layout/Floats/FloatingContext.hpp"
#include "Krystal.Web/Layout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayoutState.hpp"
#include "Krystal.Web/Layout/FormattingContexts/FormattingContext.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingConstraints.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingContext.hpp"
#include "Krystal.Web/Layout/Integration/LayoutIntegrationFormattingContextLayout.hpp"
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

    /// @brief A box's minimum and maximum content widths.
    /// @see https://drafts.csswg.org/css-sizing-3/#intrinsic-sizes
    struct IntrinsicWidths
    {
      LayoutUnit Minimum;
      LayoutUnit Maximum;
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

      KRYS_NODISCARD LayoutUnit HorizontalBorderAndPadding() const noexcept
      {
        return Border.Left + Padding.Left + Padding.Right + Border.Right;
      }

      KRYS_NODISCARD LayoutUnit VerticalBorderAndPadding() const noexcept
      {
        return Border.Top + Padding.Top + Padding.Bottom + Border.Bottom;
      }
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

    void SetBlockLayoutGeometryEdges(BoxGeometry &geometry, const BlockLayoutBoxEdges &edges) noexcept
    {
      geometry.SetHorizontalMargin({edges.Margin.Left, edges.Margin.Right});
      geometry.SetVerticalMargin({edges.Margin.Top, edges.Margin.Bottom});
      geometry.SetBorder({{edges.Border.Left, edges.Border.Right}, {edges.Border.Top, edges.Border.Bottom}});
      geometry.SetPadding(
        {{edges.Padding.Left, edges.Padding.Right}, {edges.Padding.Top, edges.Padding.Bottom}});
    }

    /// @brief Whether @p box holds inline-level content rather than block-level boxes (which a box's children
    /// never mix, once anonymous block boxes wrap the inline-level ones).
    KRYS_NODISCARD bool HasInlineContent(const ElementBox &box) noexcept
    {
      for (auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        if (!child->IsBlockLevelBox())
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Whether @p box establishes a block formatting context, which contains its floats and keeps its
    /// children's margins from collapsing with its own.
    KRYS_NODISCARD bool IsBlockFormattingContextRoot(const ElementBox &box) noexcept
    {
      return box.EstablishesBlockFormattingContext();
    }

    KRYS_NODISCARD Maybe<css::computed::Clear> ClearedFloats(const css::ComputedStyle &style) noexcept
    {
      switch (style.Clear())
      {
        case css::computed::Clear::Left:
        case css::computed::Clear::InlineStart: return css::computed::Clear::InlineStart;
        case css::computed::Clear::Right:
        case css::computed::Clear::InlineEnd:   return css::computed::Clear::InlineEnd;
        case css::computed::Clear::Both:        return css::computed::Clear::Both;
        default:                                return null;
      }
    }

    /// @brief Lays out block boxes in normal flow, and the floats among them, recording each box's geometry
    /// in a `LayoutState` as the inline formatting context and the float placement read it.
    class BlockLayout
    {
      KRYS_NON_COPY_MOVABLE(BlockLayout);

    private:
      UniquePtr<LayoutState> _layoutState;

      /// @brief The floats in inline content that the inline formatting context had laid out, for their
      /// fragments once it places them.
      HashMap<const Box *, LaidOutBlockBox> _inlineFloatLayouts;

    public:
      explicit BlockLayout(const BoxTree &tree) noexcept
      {
        _layoutState = CreateUnique<LayoutState>(
          tree.GetDocument(), tree.Root(), LayoutState::Type::Primary,
          [this](const ElementBox &floatBox, Maybe<LayoutUnit>, Maybe<LayoutUnit>, LayoutState &)
          { LayoutFloatInInlineContent(floatBox); },
          [this](const ElementBox &box, layout_integration::LogicalWidthType type)
          {
            auto widths = BorderBoxIntrinsicWidths(box);
            return type == layout_integration::LogicalWidthType::MinContent
                       || type == layout_integration::LogicalWidthType::PreferredMinimum
                     ? widths.Minimum
                     : widths.Maximum;
          },
          [](const ElementBox &, layout_integration::LogicalHeightType) { return 0_lu; },
          // FIXME: Lay out blocks inside inline boxes.
          [](const ElementBox &, LayoutPoint, InlineLayoutState &, LayoutState &) {});
      }

      KRYS_NODISCARD BoxFragment Layout(const InitialContainingBlock &root, LayoutSize viewportSize) noexcept
      {
        auto &rootGeometry = _layoutState->EnsureGeometryForBox(root);
        rootGeometry.SetContentBoxSize(viewportSize);
        auto placedFloats = CreateUnique<PlacedFloats>(root);
        BoxFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr<const Box>(&root);
        fragment.BorderBoxRect = LayoutRect(LayoutPoint {}, viewportSize);
        for (auto *child = root.FirstChild(); child; child = child->NextSibling())
        {
          const auto &childBox = Downcast<ElementBox>(*child);
          // The root element's margins don't collapse.
          auto top = ResolveBlockLayoutBoxEdges(childBox.Style(), viewportSize.Width()).Margin.Top;
          auto laidOut =
            LayoutBlockBox(childBox, viewportSize.Width(), viewportSize.Height(), 0_lu, top, *placedFloats);
          fragment.Children.push_back(krys::move(laidOut.Fragment));
        }
        return fragment;
      }

    private:
      /// @brief Lays out a block box in a containing block @p containingBlockWidth wide, and
      /// @p containingBlockHeight high if that's definite, expecting it at @p top in its parent, whose
      /// content box starts at @p contentLeft. Floats are placed in @p placedFloats, those of the block
      /// formatting context it's in. The fragment comes back at that position.
      KRYS_NODISCARD LaidOutBlockBox LayoutBlockBox(
        const ElementBox &box, LayoutUnit containingBlockWidth, Maybe<LayoutUnit> containingBlockHeight,
        LayoutUnit contentLeft, LayoutUnit top, PlacedFloats &placedFloats,
        Maybe<LayoutUnit> borderBoxWidthBesideFloats = null) noexcept
      {
        const auto &style = box.Style();
        auto edges = ResolveBlockLayoutBoxEdges(style, containingBlockWidth);
        auto &[margin, border, padding] = edges;
        auto horizontalBorderAndPadding = edges.HorizontalBorderAndPadding();
        auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
        auto isFloat = box.IsFloatingPositioned();

        // Width: the specified one, or else what's left of the containing block (or for a float, as much as
        // its content needs of that), then clamped by min and max.
        auto available =
          std::max(0_lu, containingBlockWidth - margin.Left - margin.Right - horizontalBorderAndPadding);
        auto width =
          BlockLayoutContentSize(style.Width(), containingBlockWidth, horizontalBorderAndPadding, style);
        if (!width && isFloat)
        {
          // Shrink to fit.
          // @see https://www.w3.org/TR/CSS2/visudet.html#float-width
          auto intrinsic = ContentIntrinsicWidths(box);
          width = std::min(std::max(intrinsic.Minimum, available), intrinsic.Maximum);
        }
        if (!width && borderBoxWidthBesideFloats)
        {
          // A float avoider narrowed to fit beside floats.
          width = std::max(0_lu, *borderBoxWidthBesideFloats - horizontalBorderAndPadding);
        }
        auto usedWidth = BlockLayoutClamp(
          width.value_or(available),
          BlockLayoutContentSize(style.MinWidth(), containingBlockWidth, horizontalBorderAndPadding, style),
          BlockLayoutContentSize(style.MaxWidth(), containingBlockWidth, horizontalBorderAndPadding, style));

        // Auto margins of a box in normal flow take what's left: shared if both are auto. Over-constrained,
        // the right margin gives way, which doesn't move the box. A float's are 0.
        if (auto remaining =
              containingBlockWidth - margin.Left - horizontalBorderAndPadding - usedWidth - margin.Right;
            !isFloat && remaining > 0)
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

        // Height: the specified one if it resolves, which children's percentages resolve against too; or
        // else the children's.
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

        // The float placement and the inline formatting context read the geometry of the boxes containing
        // what they lay out, from the top left of each in its containing block up.
        auto &geometry = _layoutState->EnsureGeometryForBox(box);
        SetBlockLayoutGeometryEdges(geometry, edges);
        geometry.SetContentBoxWidth(usedWidth);
        geometry.SetContentBoxHeight(definiteHeight.value_or(0_lu));
        geometry.SetTopLeft({contentLeft + margin.Left, top});

        // A block formatting context root contains its floats, and its children's margins don't collapse with
        // its own. Otherwise margins collapse with the children's unless border or padding separates them;
        // at the bottom, only if the height is auto.
        auto establishesBlockFormattingContext = IsBlockFormattingContextRoot(box);
        UniquePtr<PlacedFloats> ownFloats;
        if (establishesBlockFormattingContext)
        {
          ownFloats = CreateUnique<PlacedFloats>(box);
        }
        auto &childFloats = ownFloats ? *ownFloats : placedFloats;
        auto topAdjoinsChildren = !establishesBlockFormattingContext && border.Top == 0 && padding.Top == 0;
        auto bottomAdjoinsChildren = !establishesBlockFormattingContext && border.Bottom == 0
                                     && padding.Bottom == 0 && style.Height().IsAuto();
        auto topMargins = AdjoiningMargins {};
        topMargins.Add(margin.Top);
        auto bottomMargins = AdjoiningMargins {};
        bottomMargins.Add(margin.Bottom);

        BoxFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
        auto childContentLeft = border.Left + padding.Left;
        auto contentTop = border.Top + padding.Top;
        // The bottom of the last child that margins don't collapse through, from the content box's top, and
        // the margins after it that haven't been placed yet.
        auto contentHeight = 0_lu;
        auto pendingMargins = AdjoiningMargins {};
        auto atTop = true;
        if (HasInlineContent(box))
        {
          // Inline content: margins collapse through it only if no line has content.
          auto inlineContent = LayoutInlineContent(box, usedWidth, LayoutPoint(childContentLeft, contentTop),
                                                   childFloats, fragment);
          contentHeight = inlineContent.first;
          atTop = !inlineContent.second;
        }
        else
        {
          for (auto *child = box.FirstChild(); child; child = child->NextSibling())
          {
            const auto &childBox = Downcast<ElementBox>(*child);
            if (childBox.IsFloatingPositioned())
            {
              // A float's static position is where the content so far ends.
              PlaceFloat(childBox, box, usedWidth, definiteHeight, childContentLeft,
                         contentTop + contentHeight
                           + (atTop && topAdjoinsChildren ? 0_lu : pendingMargins.Collapsed()),
                         childFloats, fragment);
              continue;
            }

            // Where the child's border box goes: at the top of the content box if its margins collapse with
            // this box's top margin, and otherwise after the content so far and the margins between.
            // Clearance moves it below the floats it clears, and its margins no longer collapse with those
            // above.
            auto childTopMargin = ResolveBlockLayoutBoxEdges(childBox.Style(), usedWidth).Margin.Top;
            auto estimatedMargins = pendingMargins;
            estimatedMargins.Add(childTopMargin);
            auto collapsesWithTop = atTop && topAdjoinsChildren;
            auto childTop =
              contentTop + (collapsesWithTop ? 0_lu : contentHeight + estimatedMargins.Collapsed());
            auto clearance = Maybe<LayoutUnit> {};
            if (auto cleared = ClearedFloats(childBox.Style()); cleared && !childFloats.IsEmpty())
            {
              if (auto lowest = childFloats.LowestPositionOnBlockAxis(*cleared))
              {
                auto floatBottom = *lowest - OffsetInBlockFormattingContext(box, childFloats).Y();
                if (floatBottom > childTop)
                {
                  clearance = floatBottom;
                  childTop = floatBottom;
                }
              }
            }

            // A block formatting context root's border box mustn't overlap the floats beside it: it's laid
            // out as wide as the line at its top allows, and then placed beside the floats over its height,
            // or below them where it doesn't fit, as the render tree does.
            // @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
            auto avoidsFloats = IsBlockFormattingContextRoot(childBox) && !childFloats.IsEmpty();
            auto besideFloats = Maybe<FloatAvoidance> {};
            if (avoidsFloats)
            {
              besideFloats =
                AvoidFloats(box, childBox, null, usedWidth, childContentLeft, childTop, 0_lu, childFloats);
            }
            auto floatsBefore = childFloats.GetList().size();
            auto laidOut = LayoutBlockBox(childBox, usedWidth, definiteHeight, childContentLeft, childTop,
                                          childFloats, besideFloats ? besideFloats->BorderBoxWidth : null);
            auto childTopMargins = pendingMargins;
            childTopMargins.Add(laidOut.TopMargins);
            auto finalTop = clearance          ? *clearance
                            : collapsesWithTop ? contentTop
                                               : contentTop + contentHeight + childTopMargins.Collapsed();
            if (finalTop != childTop && !childFloats.IsEmpty())
            {
              // Margins collapsing through the child moved it, and floats may sit differently there: lay it
              // out again where it is.
              RemoveFloatsAfter(childFloats, floatsBefore);
              laidOut =
                LayoutBlockBox(childBox, usedWidth, definiteHeight, childContentLeft, finalTop, childFloats);
            }
            auto childLeft = besideFloats ? besideFloats->Left : childContentLeft + laidOut.Margin.Left;
            if (avoidsFloats)
            {
              auto placement =
                AvoidFloats(box, childBox, laidOut.Fragment.BorderBoxRect.Width(), usedWidth,
                            childContentLeft, finalTop, laidOut.Fragment.BorderBoxRect.Height(), childFloats);
              if (placement.Top != finalTop || placement.BorderBoxWidth != besideFloats->BorderBoxWidth)
              {
                laidOut = LayoutBlockBox(childBox, usedWidth, definiteHeight, childContentLeft, placement.Top,
                                         childFloats, placement.BorderBoxWidth);
              }
              if (placement.Top != finalTop)
              {
                // Moving below floats is clearance.
                clearance = placement.Top;
                finalTop = placement.Top;
              }
              childLeft = placement.Left;
            }
            const auto &rect = laidOut.Fragment.BorderBoxRect;
            if (clearance)
            {
              // Clearance separates the child from the margins above it.
              if (collapsesWithTop)
              {
                topMargins.Add(pendingMargins);
              }
              contentHeight = finalTop - contentTop + rect.Height();
              pendingMargins = laidOut.BottomMargins;
              atTop = false;
            }
            else if (laidOut.CollapsesThrough)
            {
              pendingMargins = childTopMargins;
              pendingMargins.Add(laidOut.BottomMargins);
            }
            else
            {
              if (collapsesWithTop)
              {
                topMargins.Add(childTopMargins);
              }
              contentHeight = finalTop - contentTop + rect.Height();
              pendingMargins = laidOut.BottomMargins;
              atTop = false;
            }
            _layoutState->EnsureGeometryForBox(childBox).SetTopLeft({childLeft, finalTop});
            laidOut.Fragment.BorderBoxRect = LayoutRect(childLeft, finalTop, rect.Width(), rect.Height());
            fragment.Children.push_back(krys::move(laidOut.Fragment));
          }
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
        // A block formatting context root's auto height reaches the bottom of its floats.
        // @see https://www.w3.org/TR/CSS2/visudet.html#root-height
        if (ownFloats)
        {
          if (auto lowest = ownFloats->LowestPositionOnBlockAxis())
          {
            contentHeight = std::max(contentHeight, *lowest - contentTop);
          }
        }

        auto height =
          definiteHeight ? *definiteHeight : BlockLayoutClamp(contentHeight, minHeight, maxHeight);
        geometry.SetContentBoxHeight(height);
        fragment.BorderBoxRect =
          LayoutRect(contentLeft + margin.Left, top, usedWidth + horizontalBorderAndPadding,
                     height + verticalBorderAndPadding);
        auto collapsesThrough = atTop && topAdjoinsChildren && verticalBorderAndPadding == 0 && height == 0;
        return LaidOutBlockBox {krys::move(fragment), margin, topMargins, bottomMargins, collapsesThrough};
      }

      /// @brief Where a float avoider goes beside the floats: its border box's top left in its parent, and
      /// its border box width if that's auto and narrowed to fit.
      struct FloatAvoidance
      {
        LayoutUnit Top;
        LayoutUnit Left;
        Maybe<LayoutUnit> BorderBoxWidth;
      };

      /// @brief Finds where @p child, a float avoider in @p parent's content box (@p contentLeft, @p width
      /// wide), goes from @p top so that a border box @p height high doesn't overlap the floats: the first
      /// position, from @p top down to each float's bottom in turn, where the line beside the floats is wide
      /// enough for @p borderBoxWidth, or for an auto width (null) at all. An auto width narrows to the line,
      /// less the margins the floats don't already take up.
      KRYS_NODISCARD FloatAvoidance AvoidFloats(const ElementBox &parent, const ElementBox &child,
                                                Maybe<LayoutUnit> borderBoxWidth, LayoutUnit width,
                                                LayoutUnit contentLeft, LayoutUnit top, LayoutUnit height,
                                                const PlacedFloats &placedFloats) const noexcept
      {
        auto widthIsAuto = !BlockLayoutContentSize(child.Style().Width(), width, 0_lu, child.Style());
        auto margin = ResolveBlockLayoutBoxEdges(child.Style(), width).Margin;
        auto contentRight = contentLeft + width;
        auto floatingContext = FloatingContext(parent, *_layoutState, placedFloats);
        auto offset = OffsetInBlockFormattingContext(parent, placedFloats).Y();
        for (auto candidateTop = top;;)
        {
          auto constraints = floatingContext.GetConstraints(candidateTop, candidateTop + height,
                                                            FloatingContext::MayBeAboveLastFloat::Yes);
          auto lineLeft = constraints.Start ? std::max(contentLeft, constraints.Start->X) : contentLeft;
          auto lineRight = constraints.End ? std::min(contentRight, constraints.End->X) : contentRight;
          if (lineLeft == contentLeft && lineRight == contentRight)
          {
            return {candidateTop, contentLeft + margin.Left, null};
          }

          auto lineWidth = lineRight - lineLeft;
          auto widthBesideFloats = borderBoxWidth.value_or(0_lu);
          if (widthIsAuto)
          {
            // A positive margin the floats already reach past isn't taken off again.
            widthBesideFloats = lineWidth - margin.Left - margin.Right;
            if (margin.Left > 0)
            {
              widthBesideFloats +=
                lineLeft > contentLeft + margin.Left ? margin.Left : lineLeft - contentLeft;
            }
            if (margin.Right > 0)
            {
              widthBesideFloats +=
                contentRight - lineRight > margin.Right ? margin.Right : contentRight - lineRight;
            }
          }
          auto left = std::max(contentLeft + margin.Left,
                               child.Style().MarginLeft().IsAuto() ? lineLeft + margin.Left : lineLeft);
          if (widthBesideFloats <= lineWidth)
          {
            return {candidateTop, left, widthIsAuto ? Maybe<LayoutUnit>(widthBesideFloats) : null};
          }

          auto nextFloatBottom = Maybe<LayoutUnit> {};
          for (const auto &item : placedFloats.GetList())
          {
            auto bottom = item.AbsoluteRectWithMargin().Bottom() - offset;
            if (bottom > candidateTop && (!nextFloatBottom || bottom < *nextFloatBottom))
            {
              nextFloatBottom = bottom;
            }
          }
          if (!nextFloatBottom)
          {
            return {candidateTop, left, widthIsAuto ? Maybe<LayoutUnit>(widthBesideFloats) : null};
          }
          candidateTop = *nextFloatBottom;
        }
      }

      /// @brief Places a float child of @p parent, whose content box starts at @p contentLeft and is @p width
      /// wide, from its static position @p staticTop, and adds its fragment to @p fragment.
      /// @see https://www.w3.org/TR/CSS2/visuren.html#float-position
      void PlaceFloat(const ElementBox &floatBox, const ElementBox &parent, LayoutUnit width,
                      Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft, LayoutUnit staticTop,
                      PlacedFloats &placedFloats, BoxFragment &fragment) noexcept
      {
        auto laidOut = LayoutBlockBox(
          floatBox, width, containingBlockHeight, contentLeft,
          staticTop + ResolveBlockLayoutBoxEdges(floatBox.Style(), width).Margin.Top, placedFloats);
        auto &geometry = _layoutState->EnsureGeometryForBox(floatBox);
        auto floatingContext = FloatingContext(parent, *_layoutState, placedFloats);
        auto topLeft = floatingContext.PositionForFloat(floatBox, geometry, {contentLeft, width});
        geometry.SetTopLeft(topLeft);
        placedFloats.Add(floatingContext.MakeFloatItem(floatBox, geometry));
        const auto &rect = laidOut.Fragment.BorderBoxRect;
        laidOut.Fragment.BorderBoxRect = LayoutRect(topLeft, rect.Size());
        fragment.Children.push_back(krys::move(laidOut.Fragment));
      }

      /// @brief Lays out a float the inline formatting context met, for it to place.
      void LayoutFloatInInlineContent(const ElementBox &floatBox) noexcept
      {
        const auto &containingBlock = FormattingContext::ContainingBlock(floatBox);
        auto width = _layoutState->GeometryForBox(containingBlock).ContentBoxWidth();
        // A float establishes its own block formatting context, so these floats are never placed in.
        auto unusedFloats = CreateUnique<PlacedFloats>(floatBox);
        _inlineFloatLayouts.insert_or_assign(
          &floatBox, LayoutBlockBox(floatBox, width, null, 0_lu, 0_lu, *unusedFloats));
      }

      /// @brief Gives the inline formatting context the margins, borders and padding of the inline boxes in
      /// @p container, and of the floats among them.
      void SetInlineBoxGeometries(const ElementBox &container, LayoutUnit containingBlockWidth) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *inlineBox = DynamicDowncast<ElementBox>(*child);
          if (!inlineBox)
          {
            continue;
          }
          auto &geometry = _layoutState->EnsureGeometryForBox(*inlineBox);
          SetBlockLayoutGeometryEdges(geometry,
                                      ResolveBlockLayoutBoxEdges(inlineBox->Style(), containingBlockWidth));
          if (!inlineBox->IsFloatingPositioned())
          {
            SetInlineBoxGeometries(*inlineBox, containingBlockWidth);
          }
        }
      }

      /// @brief Lays out @p container's inline content in lines @p width wide from @p contentTopLeft, with
      /// the inline formatting context, around the floats in @p placedFloats, adding its lines and the floats
      /// in it to @p fragment.
      /// @return The bottom of the last line with content, from the content box's top, and whether any line
      /// has content, rather than only collapsed white space.
      KRYS_NODISCARD std::pair<LayoutUnit, bool>
        LayoutInlineContent(const ElementBox &container, LayoutUnit width, LayoutPoint contentTopLeft,
                            PlacedFloats &placedFloats, BoxFragment &fragment) noexcept
      {
        SetInlineBoxGeometries(container, width);
        auto floatsBefore = placedFloats.GetList().size();
        auto parentBlockLayoutState = BlockLayoutState {placedFloats, {}};
        auto inlineFormattingContext =
          InlineFormattingContext {container, *_layoutState, parentBlockLayoutState};
        auto constraints = ConstraintsForInlineContent {
          ConstraintsForInFlowContent {HorizontalConstraints {contentTopLeft.X(), width}, contentTopLeft.Y()},
          contentTopLeft.X(), LayoutSize {width, 0_lu}};
        auto result = inlineFormattingContext.Layout(constraints);
        const auto &displayContent = result.DisplayContent;

        auto height = 0_lu;
        auto hasContent = false;
        for (const auto &line : displayContent.LineList)
        {
          LineFragment lineFragment;
          lineFragment.LineBoxRect = LayoutRect(line.LineBoxRect());
          fragment.Lines.push_back(krys::move(lineFragment));
          if (line.HasContentfulInFlowBox())
          {
            height = LayoutUnit(line.LineBoxRect().MaxY()) - contentTopLeft.Y();
            hasContent = true;
          }
        }
        auto firstLine = fragment.Lines.size() - displayContent.LineList.size();
        for (const auto &displayBox : displayContent.BoxList)
        {
          if (displayBox.IsRootInlineBox())
          {
            continue;
          }
          InlineFragment item;
          item.GeneratingBox = ShareCheckedPtr<const Box>(&displayBox.LayoutBox());
          item.Rect = LayoutRect(displayBox.VisualRectIgnoringBlockDirection());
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
          fragment.Lines[firstLine + displayBox.LineIndex()].Items.push_back(krys::move(item));
        }

        // The floats the lines placed, where they put them in the container.
        const auto &floats = placedFloats.GetList();
        for (auto index = floatsBefore; index < floats.size(); ++index)
        {
          const auto *floatBox = floats[index].LayoutBox();
          auto it = floatBox ? _inlineFloatLayouts.find(floatBox) : _inlineFloatLayouts.end();
          if (it == _inlineFloatLayouts.end())
          {
            continue;
          }
          auto floatFragment = krys::move(it->second.Fragment);
          _inlineFloatLayouts.erase(it);
          const auto &rect = floatFragment.BorderBoxRect;
          floatFragment.BorderBoxRect =
            LayoutRect(BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*floatBox)), rect.Size());
          fragment.Children.push_back(krys::move(floatFragment));
        }
        return {height, hasContent};
      }

      /// @brief The top left of @p box's border box in the block formatting context @p placedFloats belongs
      /// to.
      KRYS_NODISCARD LayoutPoint
        OffsetInBlockFormattingContext(const ElementBox &box, const PlacedFloats &placedFloats) const noexcept
      {
        auto offset = LayoutPoint {};
        for (const auto *ancestor = &box; ancestor != &placedFloats.BlockFormattingContextRoot();
             ancestor = &ancestor->Parent())
        {
          offset.MoveBy(BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*ancestor)));
        }
        return offset;
      }

      static void RemoveFloatsAfter(PlacedFloats &placedFloats, size_t count) noexcept
      {
        List<const Box *> boxes;
        const auto &floats = placedFloats.GetList();
        for (auto index = count; index < floats.size(); ++index)
        {
          boxes.push_back(floats[index].LayoutBox());
        }
        for (const auto *box : boxes)
        {
          (void)placedFloats.Remove(*box);
        }
      }

      /// @brief @p box's minimum and maximum content widths.
      KRYS_NODISCARD IntrinsicWidths ContentIntrinsicWidths(const ElementBox &box) noexcept
      {
        auto widths = IntrinsicWidths {};
        if (HasInlineContent(box))
        {
          // Percentages of the inline boxes' margins and padding don't count.
          SetInlineBoxGeometries(box, 0_lu);
          const auto *blockFormattingContextRoot = &box;
          while (!IsBlockFormattingContextRoot(*blockFormattingContextRoot))
          {
            blockFormattingContextRoot = &blockFormattingContextRoot->Parent();
          }
          auto placedFloats = CreateUnique<PlacedFloats>(*blockFormattingContextRoot);
          auto parentBlockLayoutState = BlockLayoutState {*placedFloats, {}};
          auto inlineFormattingContext = InlineFormattingContext {box, *_layoutState, parentBlockLayoutState};
          auto [minimum, maximum] = inlineFormattingContext.MinimumMaximumContentSize();
          return {minimum, maximum};
        }
        // Floats in a row sit side by side, so their widths add up, on each side, until a box that clears
        // them or a block box below them.
        auto leftFloatsWidth = 0_lu;
        auto rightFloatsWidth = 0_lu;
        for (auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          const auto &childBox = Downcast<ElementBox>(*child);
          const auto &childStyle = childBox.Style();
          auto isFloat = childBox.IsFloatingPositioned();
          // Text flows around the floats beside it, so an anonymous block's inline content avoids them as a
          // block formatting context root does.
          auto avoidsFloats = !isFloat
                              && (IsBlockFormattingContextRoot(childBox)
                                  || (childBox.IsAnonymous() && HasInlineContent(childBox)));
          if (isFloat || avoidsFloats)
          {
            auto clear = ClearedFloats(childStyle);
            if (clear == css::computed::Clear::InlineStart || clear == css::computed::Clear::Both)
            {
              widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
              leftFloatsWidth = 0_lu;
            }
            if (clear == css::computed::Clear::InlineEnd || clear == css::computed::Clear::Both)
            {
              widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
              rightFloatsWidth = 0_lu;
            }
          }

          auto childWidths = BorderBoxIntrinsicWidths(childBox);
          auto edges = ResolveBlockLayoutBoxEdges(childStyle, 0_lu);
          widths.Minimum =
            std::max(widths.Minimum, childWidths.Minimum + edges.Margin.Left + edges.Margin.Right);
          auto maximum = childWidths.Maximum + edges.Margin.Left + edges.Margin.Right;
          if (isFloat)
          {
            auto side = childStyle.UsedFloat();
            (side == css::computed::Float::Left || side == css::computed::Float::InlineStart
               ? leftFloatsWidth
               : rightFloatsWidth) += maximum;
            continue;
          }
          if (avoidsFloats)
          {
            // It sits beside the floats, whose widths take the place of the positive margins they reach past.
            auto left = edges.Margin.Left > 0_lu ? std::max(leftFloatsWidth, edges.Margin.Left)
                                                 : leftFloatsWidth + edges.Margin.Left;
            auto right = edges.Margin.Right > 0_lu ? std::max(rightFloatsWidth, edges.Margin.Right)
                                                   : rightFloatsWidth + edges.Margin.Right;
            maximum = std::max(childWidths.Maximum + left + right, leftFloatsWidth + rightFloatsWidth);
          }
          else
          {
            widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
          }
          leftFloatsWidth = 0_lu;
          rightFloatsWidth = 0_lu;
          widths.Maximum = std::max(widths.Maximum, maximum);
        }
        widths.Maximum = std::max(widths.Maximum, leftFloatsWidth + rightFloatsWidth);
        return {std::max(0_lu, widths.Minimum), std::max(0_lu, widths.Maximum)};
      }

      /// @brief @p box's minimum and maximum widths, with its borders and padding: its specified width if it
      /// isn't a percentage, or else its content's.
      KRYS_NODISCARD IntrinsicWidths BorderBoxIntrinsicWidths(const ElementBox &box) noexcept
      {
        const auto &style = box.Style();
        auto borderAndPadding = ResolveBlockLayoutBoxEdges(style, 0_lu).HorizontalBorderAndPadding();
        auto widths = IntrinsicWidths {};
        if (auto width = BlockLayoutContentSize(style.Width(), null, borderAndPadding, style))
        {
          widths = {*width, *width};
        }
        else
        {
          widths = ContentIntrinsicWidths(box);
        }
        auto minimum = BlockLayoutContentSize(style.MinWidth(), null, borderAndPadding, style);
        auto maximum = BlockLayoutContentSize(style.MaxWidth(), null, borderAndPadding, style);
        return {BlockLayoutClamp(widths.Minimum, minimum, maximum) + borderAndPadding,
                BlockLayoutClamp(widths.Maximum, minimum, maximum) + borderAndPadding};
      }
    };
  }

  BoxFragment LayoutBoxTree(const BoxTree &tree, LayoutSize viewportSize) noexcept
  {
    auto layout = CreateUnique<BlockLayout>(tree);
    return layout->Layout(tree.Root(), viewportSize);
  }
}
