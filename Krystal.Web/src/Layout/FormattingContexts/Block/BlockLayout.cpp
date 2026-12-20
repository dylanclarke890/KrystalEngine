#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowQueries.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Layout/Floats/FloatingContext.hpp"
#include "Krystal.Web/Layout/Floats/PlacedFloats.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayoutState.hpp"
#include "Krystal.Web/Layout/FormattingContexts/FormattingContext.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingConstraints.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingContext.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingUtils.hpp"
#include "Krystal.Web/Layout/Integration/LayoutIntegrationFormattingContextLayout.hpp"
#include "Krystal.Web/Layout/LayoutState.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBoxInlines.hpp"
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

      /// @brief The baseline of its last line box in normal flow, from its border box's top, if it has one.
      Maybe<LayoutUnit> Baseline;
    };

    /// @brief What a block container's inline content came to.
    struct InlineContentLayout
    {
      /// @brief The bottom of the last line with content, from the content box's top.
      LayoutUnit Height;

      /// @brief Whether any line has content, rather than only collapsed white space.
      bool HasContent {false};

      /// @brief The last line with content's baseline, from the container's border box's top.
      Maybe<LayoutUnit> Baseline;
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

    /// @brief Whether @p box's content is lines: it has no in-flow block-level children.
    KRYS_NODISCARD bool HoldsLines(const ElementBox &box) noexcept
    {
      for (auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        if (child->IsBlockLevelBox() && child->IsInFlow())
        {
          return false;
        }
      }
      return true;
    }

    /// @brief Whether @p box establishes a block formatting context, which contains its floats and keeps its
    /// children's margins from collapsing with its own.
    KRYS_NODISCARD bool IsBlockFormattingContextRoot(const ElementBox &box) noexcept
    {
      return box.EstablishesBlockFormattingContext();
    }

    /// @brief The used value of an inset property, in a containing block @p basis wide or high if that's
    /// definite, or nothing if it's auto or a percentage of an indefinite size.
    template <typename TInset>
    KRYS_NODISCARD Maybe<LayoutUnit> BlockLayoutInset(const TInset &inset, Maybe<LayoutUnit> basis,
                                                      const css::ComputedStyle &style) noexcept
    {
      auto lengthPercentage = inset.TryLengthPercentage();
      if (!lengthPercentage || (lengthPercentage->IsPercentOrCalculated() && !basis))
      {
        return {};
      }
      return css::ToUsed<LayoutUnit>(*lengthPercentage, basis.value_or(0_lu), style.UsedZoomForLength());
    }

    /// @brief How far `position: relative` moves a box from where it's laid out, in a containing block
    /// @p containingBlockWidth wide and @p containingBlockHeight high if that's definite: by left, or else
    /// by right the other way; and by top, or else by bottom, where a percentage of an indefinite height
    /// doesn't apply.
    /// @see https://drafts.csswg.org/css-position-3/#relpos-insets
    KRYS_NODISCARD LayoutSize RelativePositionOffset(const css::ComputedStyle &style,
                                                     LayoutUnit containingBlockWidth,
                                                     Maybe<LayoutUnit> containingBlockHeight) noexcept
    {
      // FIXME: Sticky positioning.
      if (style.Position() != css::computed::PositionType::Relative)
      {
        return {};
      }
      auto left = BlockLayoutInset(style.Left(), containingBlockWidth, style);
      auto right = BlockLayoutInset(style.Right(), containingBlockWidth, style);
      auto top = BlockLayoutInset(style.Top(), containingBlockHeight, style);
      auto bottom = BlockLayoutInset(style.Bottom(), containingBlockHeight, style);
      return {left ? *left : right ? -*right : 0_lu, top ? *top : bottom ? -*bottom : 0_lu};
    }

    /// @brief The box an absolutely positioned box is placed in: the nearest positioned ancestor, or for a
    /// fixed one the nearest that contains fixed boxes, or else the initial containing block.
    /// @see https://www.w3.org/TR/CSS2/visudet.html#containing-block-details
    KRYS_NODISCARD const ElementBox &OutOfFlowContainingBlock(const Box &box) noexcept
    {
      // FIXME: A positioned inline box contains the absolutely positioned boxes in it, in a box formed from
      // its first and last fragments; they're placed in the nearest block-level one's instead.
      for (const auto *ancestor = &box.Parent();; ancestor = &ancestor->Parent())
      {
        auto contains = box.IsFixedPositioned() ? ancestor->IsContainingBlockForFixedPosition()
                                                : ancestor->IsContainingBlockForOutOfFlowPosition();
        if (Is<InitialContainingBlock>(*ancestor) || (contains && !ancestor->IsInlineBox()))
        {
          return *ancestor;
        }
      }
    }

    /// @brief A replaced box's content size in a containing block @p containingBlockWidth wide (and
    /// @p containingBlockHeight high if that's definite): its specified width and height, with an auto one
    /// from the other by its natural aspect ratio, or else its natural size, each then clamped by its min and
    /// max.
    /// @see https://www.w3.org/TR/CSS2/visudet.html#inline-replaced-width
    /// @see https://www.w3.org/TR/CSS2/visudet.html#inline-replaced-height
    KRYS_NODISCARD LayoutSize ReplacedContentSize(const ElementBox &box, LayoutUnit containingBlockWidth,
                                                  Maybe<LayoutUnit> containingBlockHeight,
                                                  const BlockLayoutBoxEdges &edges) noexcept
    {
      // FIXME: The constraint table for min and max sizes when both the width and height are auto.
      const auto &style = box.Style();
      auto horizontalBorderAndPadding = edges.HorizontalBorderAndPadding();
      auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
      auto width =
        BlockLayoutContentSize(style.Width(), containingBlockWidth, horizontalBorderAndPadding, style);
      auto height =
        BlockLayoutContentSize(style.Height(), containingBlockHeight, verticalBorderAndPadding, style);
      auto naturalSize = box.HasIntrinsicWidth() ? box.IntrinsicWidth() : 0_lu;
      auto naturalHeight = box.HasIntrinsicHeight() ? box.IntrinsicHeight() : 0_lu;
      auto hasRatio = naturalSize > 0 && naturalHeight > 0;
      auto usedWidth = width ? *width
                       : height && hasRatio
                         ? LayoutUnit(height->ToFloat() * naturalSize.ToFloat() / naturalHeight.ToFloat())
                         : naturalSize;
      usedWidth = BlockLayoutClamp(
        usedWidth,
        BlockLayoutContentSize(style.MinWidth(), containingBlockWidth, horizontalBorderAndPadding, style),
        BlockLayoutContentSize(style.MaxWidth(), containingBlockWidth, horizontalBorderAndPadding, style));
      auto usedHeight = height ? *height
                        : hasRatio
                          ? LayoutUnit(usedWidth.ToFloat() * naturalHeight.ToFloat() / naturalSize.ToFloat())
                          : naturalHeight;
      usedHeight = BlockLayoutClamp(
        usedHeight,
        BlockLayoutContentSize(style.MinHeight(), containingBlockHeight, verticalBorderAndPadding, style),
        BlockLayoutContentSize(style.MaxHeight(), containingBlockHeight, verticalBorderAndPadding, style));
      return {usedWidth, usedHeight};
    }

    /// @brief Whether @p box, block-level and in normal flow, mustn't overlap the floats beside it: it
    /// establishes a block formatting context, or it's replaced.
    /// @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
    KRYS_NODISCARD bool AvoidsFloats(const ElementBox &box) noexcept
    {
      return IsBlockFormattingContextRoot(box) || box.IsReplacedBox();
    }

    /// @brief The box establishing the block formatting context @p box is in, or @p box if it establishes
    /// one.
    KRYS_NODISCARD const ElementBox &BlockFormattingContextRootOf(const ElementBox &box) noexcept
    {
      const auto *root = &box;
      while (!IsBlockFormattingContextRoot(*root))
      {
        root = &root->Parent();
      }
      return *root;
    }

    /// @brief Whether a list marker in @p style is a bullet, drawn rather than its text.
    KRYS_NODISCARD bool IsBulletMarker(const css::ComputedStyle &style) noexcept
    {
      const auto &listStyleType = style.ListStyleType();
      return listStyleType.IsDisc() || listStyleType.IsCircle() || listStyleType.IsSquare();
    }

    /// @brief How far a list marker's line reaches above and below its baseline for @p text in @p style:
    /// its primary font's ascent and descent with half the leading each, or with `line-height: normal`, the
    /// largest of those of the fonts the text uses that are taller than the primary one, as the render
    /// tree's markers measure them.
    KRYS_NODISCARD Pair<int32, int32> ListMarkerLayoutBounds(const css::ComputedStyle &style,
                                                             utf8_stringview text) noexcept
    {
      auto ascentAndDescent = [](const FontMetrics &metrics, float lineHeight)
      {
        auto ascent = std::round(metrics.Ascent);
        auto descent = std::round(metrics.Descent);
        auto halfLeading = (lineHeight - (ascent + descent)) / 2.f;
        return Pair<int32, int32> {static_cast<int32>(std::floor(ascent + halfLeading)),
                                   static_cast<int32>(std::ceil(descent + halfLeading))};
      };
      const auto &primaryMetrics = style.MetricsOfPrimaryFont();
      if (!style.LineHeight().IsNormal())
      {
        return ascentAndDescent(primaryMetrics, std::floor(style.ComputedLineHeight()));
      }
      auto bounds = ascentAndDescent(primaryMetrics, std::round(primaryMetrics.LineSpacing));
      auto primaryHeight = std::round(primaryMetrics.Height());
      HashSet<RefPtr<const Font>> fallbackFonts;
      (void)style.GetFontCascade().Width(
        TextRun {.Text = text, .Direction = style.GetWritingMode().BidiDirection()}, &fallbackFonts);
      for (const auto &font : fallbackFonts)
      {
        const auto &metrics = font->Metrics();
        if (primaryHeight >= std::floor(metrics.Height()))
        {
          continue;
        }
        auto fallbackBounds = ascentAndDescent(metrics, std::round(metrics.LineSpacing));
        bounds.first = std::max(bounds.first, fallbackBounds.first);
        bounds.second = std::max(bounds.second, fallbackBounds.second);
      }
      return bounds;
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
      const BoxTree &_tree;
      UniquePtr<LayoutState> _layoutState;

      /// @brief The floats and atomic inline-level boxes in inline content that the inline formatting
      /// context had laid out, for their fragments once it places them.
      HashMap<const Box *, LaidOutBlockBox> _inlineContentLayouts;

    public:
      explicit BlockLayout(const BoxTree &tree) noexcept : _tree(tree)
      {
        _layoutState = CreateUnique<LayoutState>(
          tree.GetDocument(), tree.Root(), LayoutState::Type::Primary,
          [this](const ElementBox &box, Maybe<LayoutUnit>, Maybe<LayoutUnit>, LayoutState &)
          { LayoutBoxInInlineContent(box); },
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
          laidOut.Fragment.BorderBoxRect.Move(
            RelativePositionOffset(childBox.Style(), viewportSize.Width(), viewportSize.Height()));
          fragment.Children.push_back(krys::move(laidOut.Fragment));
        }
        PlaceOutOfFlowBoxes(root, fragment, LayoutRect(LayoutPoint {}, viewportSize));
        return fragment;
      }

    private:
      /// @brief Lays out a block box in a containing block @p containingBlockWidth wide, and
      /// @p containingBlockHeight high if that's definite, expecting it at @p top in its parent, whose
      /// content box starts at @p contentLeft. Floats are placed in @p placedFloats, those of the block
      /// formatting context it's in. The fragment comes back at that position. An absolutely positioned box's
      /// @p insetContentWidth, and @p insetContentHeight if it's definite, come from its insets.
      KRYS_NODISCARD LaidOutBlockBox LayoutBlockBox(const ElementBox &box, LayoutUnit containingBlockWidth,
                                                    Maybe<LayoutUnit> containingBlockHeight,
                                                    LayoutUnit contentLeft, LayoutUnit top,
                                                    PlacedFloats &placedFloats,
                                                    Maybe<LayoutUnit> borderBoxWidthBesideFloats = null,
                                                    Maybe<LayoutUnit> insetContentWidth = null,
                                                    Maybe<LayoutUnit> insetContentHeight = null) noexcept
      {
        const auto &style = box.Style();
        auto edges = ResolveBlockLayoutBoxEdges(style, containingBlockWidth);
        auto &[margin, border, padding] = edges;
        auto horizontalBorderAndPadding = edges.HorizontalBorderAndPadding();
        auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
        auto isFloat = box.IsFloatingPositioned();
        // Floats and inline-blocks shrink to fit, and their auto margins are 0.
        // @see https://www.w3.org/TR/CSS2/visudet.html#float-width
        // @see https://www.w3.org/TR/CSS2/visudet.html#inlineblock-width
        auto shrinksToFit = (isFloat || box.IsInlineBlockBox()) && !box.IsReplacedBox();
        // A replaced box's size comes from its content.
        auto replacedSize =
          box.IsReplacedBox() && !insetContentWidth
            ? Maybe<LayoutSize>(ReplacedContentSize(box, containingBlockWidth, containingBlockHeight, edges))
            : null;
        if (replacedSize)
        {
          insetContentWidth = replacedSize->Width();
          insetContentHeight = replacedSize->Height();
        }

        // Width: the specified one, or else what's left of the containing block (or for a float, as much as
        // its content needs of that), then clamped by min and max.
        auto available =
          std::max(0_lu, containingBlockWidth - margin.Left - margin.Right - horizontalBorderAndPadding);
        auto width = insetContentWidth ? insetContentWidth
                                       : BlockLayoutContentSize(style.Width(), containingBlockWidth,
                                                                horizontalBorderAndPadding, style);
        if (!width && shrinksToFit)
        {
          auto intrinsic = ContentIntrinsicWidths(box);
          width = std::min(std::max(intrinsic.Minimum, available), intrinsic.Maximum);
        }
        if (!width && borderBoxWidthBesideFloats)
        {
          // A float avoider narrowed to fit beside floats.
          width = std::max(0_lu, *borderBoxWidthBesideFloats - horizontalBorderAndPadding);
        }
        auto usedWidth = insetContentWidth
                           ? *insetContentWidth
                           : BlockLayoutClamp(width.value_or(available),
                                              BlockLayoutContentSize(style.MinWidth(), containingBlockWidth,
                                                                     horizontalBorderAndPadding, style),
                                              BlockLayoutContentSize(style.MaxWidth(), containingBlockWidth,
                                                                     horizontalBorderAndPadding, style));

        // Auto margins of a block-level box in normal flow take what's left: shared if both are auto.
        // Over-constrained, the right margin gives way, which doesn't move the box. A float's and an
        // inline-level box's are 0.
        if (auto remaining =
              containingBlockWidth - margin.Left - horizontalBorderAndPadding - usedWidth - margin.Right;
            !isFloat && box.IsBlockLevelBox() && (!insetContentWidth || replacedSize) && remaining > 0)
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
        if (insetContentHeight)
        {
          definiteHeight = insetContentHeight;
        }
        else if (definiteHeight)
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
        // The baseline of the last line box in normal flow: the last line with content's, or else that of the
        // last in-flow child that has one.
        auto baseline = Maybe<LayoutUnit> {};
        if (HasInlineContent(box))
        {
          // Inline content: margins collapse through it only if no line has content.
          auto inlineContent = LayoutInlineContent(
            box, usedWidth, definiteHeight, LayoutPoint(childContentLeft, contentTop), childFloats, fragment);
          contentHeight = inlineContent.Height;
          atTop = !inlineContent.HasContent;
          baseline = inlineContent.Baseline;
        }
        else
        {
          for (auto *child = box.FirstChild(); child; child = child->NextSibling())
          {
            const auto &childBox = Downcast<ElementBox>(*child);
            if (childBox.IsOutOfFlowPositioned())
            {
              // An absolutely positioned box's static position is where its top margin edge would be in flow,
              // after the content so far and the margins below it (its own don't collapse with them). It's
              // placed once its containing block is laid out.
              BoxFragment placeholder;
              placeholder.GeneratingBox = ShareCheckedPtr<const Box>(&childBox);
              placeholder.BorderBoxRect = LayoutRect(
                childContentLeft,
                contentTop
                  + (atTop && topAdjoinsChildren ? 0_lu : contentHeight + pendingMargins.Collapsed()),
                0_lu, 0_lu);
              fragment.Children.push_back(krys::move(placeholder));
              continue;
            }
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

            // A float avoider's border box mustn't overlap the floats beside it: it's laid
            // out as wide as the line at its top allows, and then placed beside the floats over its height,
            // or below them where it doesn't fit, as the render tree does.
            // @see https://www.w3.org/TR/CSS2/visuren.html#bfc-next-to-float
            auto avoidsFloats = AvoidsFloats(childBox) && !childFloats.IsEmpty();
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
            // Relative positioning moves the box where it's painted, and not the boxes around it.
            auto childPosition = LayoutPoint(childLeft, finalTop);
            childPosition.Move(RelativePositionOffset(childBox.Style(), usedWidth, definiteHeight));
            laidOut.Fragment.BorderBoxRect = LayoutRect(childPosition, rect.Size());
            // A child that holds lines but has none with content gives no baseline; otherwise one whose
            // overflow isn't visible has its bottom margin edge as its baseline.
            if (!HoldsLines(childBox) || laidOut.Baseline)
            {
              if (childBox.Style().OverflowY() != css::computed::Overflow::Visible)
              {
                baseline = finalTop + rect.Height() + laidOut.Margin.Bottom;
              }
              else if (laidOut.Baseline)
              {
                baseline =
                  LayoutUnit(InlineFormattingUtils::SnapToInt((finalTop + *laidOut.Baseline).ToFloat(), box,
                                                              InlineFormattingUtils::SnapDirection::Floor));
              }
            }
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
        fragment.ContentBoxRect = LayoutRect(childContentLeft, contentTop, usedWidth, height);
        // The absolutely positioned boxes it contains are placed in its padding box, now that it's sized.
        if (box.IsContainingBlockForOutOfFlowPosition())
        {
          PlaceOutOfFlowBoxes(box, fragment,
                              LayoutRect(border.Left, border.Top, usedWidth + padding.Left + padding.Right,
                                         height + padding.Top + padding.Bottom));
        }
        auto collapsesThrough = atTop && topAdjoinsChildren && verticalBorderAndPadding == 0 && height == 0;
        return LaidOutBlockBox {krys::move(fragment), margin,           topMargins,
                                bottomMargins,        collapsesThrough, krys::move(baseline)};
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
        // A replaced box's width comes from its content, so it doesn't narrow.
        auto widthIsAuto = !child.IsReplacedBox()
                           && !BlockLayoutContentSize(child.Style().Width(), width, 0_lu, child.Style());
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
        auto position = topLeft;
        position.Move(RelativePositionOffset(floatBox.Style(), width, containingBlockHeight));
        laidOut.Fragment.BorderBoxRect = LayoutRect(position, rect.Size());
        fragment.Children.push_back(krys::move(laidOut.Fragment));
      }

      /// @brief Lays out a float or an atomic inline-level box the inline formatting context met, for it to
      /// place, giving an inline-block's baseline to the line it's on.
      void LayoutBoxInInlineContent(const ElementBox &box) noexcept
      {
        // A list marker's geometry is set with the inline boxes'.
        if (box.IsListMarkerBox())
        {
          return;
        }
        const auto &containingBlock = FormattingContext::ContainingBlock(box);
        auto width = _layoutState->GeometryForBox(containingBlock).ContentBoxWidth();
        // It establishes its own block formatting context, or is replaced, so these floats are never placed
        // in.
        auto unusedFloats = CreateUnique<PlacedFloats>(BlockFormattingContextRootOf(box));
        auto laidOut = LayoutBlockBox(box, width, null, 0_lu, 0_lu, *unusedFloats);
        // An inline-block's baseline is its last line box's, unless it has none or its overflow isn't
        // visible, when it's the bottom margin edge (which the line takes when the box gives none).
        // @see https://www.w3.org/TR/CSS2/visudet.html#propdef-vertical-align
        if (!box.IsFloatingPositioned() && laidOut.Baseline && css::computed::IsOverflowVisible(box.Style()))
        {
          const_cast<ElementBox &>(box).SetBaselineForIntegration(laidOut.Margin.Top + *laidOut.Baseline);
        }
        _inlineContentLayouts.insert_or_assign(&box, krys::move(laidOut));
      }

      /// @brief Gives the inline formatting context the margins, borders and padding of the inline boxes in
      /// @p container, and of the floats among them, and the geometry of its list marker. An outside marker
      /// is placed from its list item's edge once @p container is being laid out, in place.
      void SetInlineBoxGeometries(const ElementBox &container, LayoutUnit containingBlockWidth,
                                  bool isInPlace = false) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *inlineBox = DynamicDowncast<ElementBox>(*child);
          if (!inlineBox)
          {
            continue;
          }
          if (inlineBox->IsListMarkerBox())
          {
            SetListMarkerGeometry(*inlineBox, isInPlace);
            continue;
          }
          auto &geometry = _layoutState->EnsureGeometryForBox(*inlineBox);
          SetBlockLayoutGeometryEdges(geometry,
                                      ResolveBlockLayoutBoxEdges(inlineBox->Style(), containingBlockWidth));
          if (inlineBox->IsInlineBox())
          {
            SetInlineBoxGeometries(*inlineBox, containingBlockWidth, isInPlace);
          }
        }
      }

      /// @brief Gives the inline formatting context a list marker's geometry, as the render tree's markers
      /// size themselves: a bullet is a square a third of the ascent across with a margin, and text is as
      /// wide as it measures; both are as high as the font. An outside marker's margins pull it out of the
      /// line to its start, by its width and a gap, from the list item's content edge when @p fromListItem.
      /// @see https://drafts.csswg.org/css-lists-3/#list-style-position-property
      void SetListMarkerGeometry(const ElementBox &marker, bool fromListItem) noexcept
      {
        const auto &style = marker.Style();
        const auto &metrics = style.MetricsOfPrimaryFont();
        auto roundedAscent = metrics.RoundedAscent();
        auto text = _tree.MarkerText(marker);
        auto isBullet = IsBulletMarker(style);
        auto width = isBullet ? LayoutUnit((roundedAscent * 2 / 3 + 1) / 2 + 2)
                              : LayoutUnit(style.GetFontCascade().Width(TextRun {.Text = text}));

        // The gap between an outside marker and the line is 7px, and for a bullet, a third of the ascent
        // more on each side.
        constexpr auto markerGap = 7;
        auto offset = roundedAscent * 2 / 3;
        auto marginStart = 0_lu;
        auto marginEnd = 0_lu;
        if (!marker.IsListMarkerOutside())
        {
          if (isBullet)
          {
            marginStart = LayoutUnit(-1);
            marginEnd = LayoutUnit(roundedAscent) - width + 1;
          }
        }
        else if (isBullet)
        {
          marginStart = LayoutUnit(-offset - markerGap - 1);
          marginEnd = LayoutUnit(offset + markerGap + 1) - width;
        }
        else if (!text.empty())
        {
          auto isString = style.ListStyleType().IsString();
          marginStart = -width - (isString ? 0_lu : LayoutUnit(offset / 2));
          marginEnd = isString ? 0_lu : LayoutUnit(offset / 2);
        }
        if (marker.IsListMarkerOutside() && fromListItem)
        {
          // Its margins are from the list item's content edge, not its line's.
          auto fromLine = 0_lu;
          for (const auto *ancestor = &marker.Parent();; ancestor = &ancestor->Parent())
          {
            const auto &geometry = _layoutState->GeometryForBox(*ancestor);
            fromLine -= geometry.BorderStart() + geometry.PaddingStart();
            if (ancestor->Style().Display() == css::computed::Display::ListItem
                || Is<InitialContainingBlock>(*ancestor))
            {
              break;
            }
            fromLine -= geometry.MarginStart();
          }
          // FIXME: The offset of a nested list's marker that shares its line with its list item's.
          marginStart += fromLine;
          marginEnd -= fromLine;
        }

        auto &geometry = _layoutState->EnsureGeometryForBox(marker);
        geometry.SetBorder({});
        geometry.SetPadding({});
        geometry.SetHorizontalMargin({marginStart, marginEnd});
        geometry.SetVerticalMargin({});
        geometry.SetContentBoxWidth(width);
        geometry.SetContentBoxHeight(LayoutUnit(metrics.RoundedHeight()));

        // Its baseline is its font's, centred in its line height.
        auto fontHeight = std::round(LayoutUnit(metrics.Ascent).ToFloat())
                          + std::round(LayoutUnit(metrics.Descent).ToFloat());
        auto lineHeight = LayoutUnit::FromFloatCeil(style.ComputedLineHeight()).ToFloat();
        auto &mutableMarker = const_cast<ElementBox &>(marker);
        mutableMarker.SetBaselineForIntegration(
          LayoutUnit(std::floor(LayoutUnit(roundedAscent + (lineHeight - fontHeight) / 2).ToFloat())));
        mutableMarker.SetListMarkerLayoutBounds(ListMarkerLayoutBounds(style, text));
      }

      /// @brief Lays out @p container's inline content in lines @p width wide (and @p height high, if that's
      /// definite) from @p contentTopLeft, with the inline formatting context, around the floats in
      /// @p placedFloats, adding its lines, the floats in it and its absolutely positioned boxes' static
      /// positions to @p fragment.
      KRYS_NODISCARD InlineContentLayout LayoutInlineContent(const ElementBox &container, LayoutUnit width,
                                                             Maybe<LayoutUnit> height,
                                                             LayoutPoint contentTopLeft,
                                                             PlacedFloats &placedFloats,
                                                             BoxFragment &fragment) noexcept
      {
        SetInlineBoxGeometries(container, width, true);
        auto floatsBefore = placedFloats.GetList().size();
        auto parentBlockLayoutState = BlockLayoutState {placedFloats, {}};
        auto inlineFormattingContext =
          InlineFormattingContext {container, *_layoutState, parentBlockLayoutState};
        auto constraints = ConstraintsForInlineContent {
          ConstraintsForInFlowContent {HorizontalConstraints {contentTopLeft.X(), width}, contentTopLeft.Y()},
          contentTopLeft.X(), LayoutSize {width, 0_lu}};
        auto result = inlineFormattingContext.Layout(constraints);
        const auto &displayContent = result.DisplayContent;

        auto laidOut = InlineContentLayout {};
        for (const auto &line : displayContent.LineList)
        {
          LineFragment lineFragment;
          lineFragment.LineBoxRect = LayoutRect(line.LineBoxRect());
          fragment.Lines.push_back(krys::move(lineFragment));
          if (line.HasContentfulInFlowBox())
          {
            laidOut.Height = LayoutUnit(line.LineBoxRect().MaxY()) - contentTopLeft.Y();
            laidOut.HasContent = true;
            laidOut.Baseline = LayoutUnit(InlineFormattingUtils::SnapToInt(
              line.LineBoxTop() + line.Baseline(), container, InlineFormattingUtils::SnapDirection::Floor));
          }
        }
        auto firstLine = fragment.Lines.size() - displayContent.LineList.size();
        // Relatively positioned inline boxes move with what's in them.
        HashMap<const Box *, LayoutSize> relativeOffsets;
        auto relativeOffset = [&](const Box &box)
        {
          auto offset = LayoutSize {};
          for (const auto *ancestor = &box; ancestor != &container; ancestor = &ancestor->Parent())
          {
            auto it = relativeOffsets.find(ancestor);
            if (it == relativeOffsets.end())
            {
              it = relativeOffsets
                     .insert_or_assign(ancestor, RelativePositionOffset(ancestor->Style(), width, height))
                     .first;
            }
            offset += it->second;
          }
          return offset;
        };
        for (const auto &displayBox : displayContent.BoxList)
        {
          if (displayBox.IsRootInlineBox())
          {
            continue;
          }
          InlineFragment item;
          item.GeneratingBox = ShareCheckedPtr<const Box>(&displayBox.LayoutBox());
          item.Rect = LayoutRect(displayBox.VisualRectIgnoringBlockDirection());
          item.Rect.Move(relativeOffset(displayBox.LayoutBox()));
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
          else if (const auto &box = displayBox.LayoutBox(); box.IsListMarkerBox())
          {
            // A list marker's fragment goes where the line put it.
            const auto &geometry = _layoutState->GeometryForBox(box);
            BoxFragment markerFragment;
            markerFragment.GeneratingBox = ShareCheckedPtr<const Box>(&box);
            markerFragment.BorderBoxRect = LayoutRect(item.Rect.Location(), geometry.ContentBoxSize());
            markerFragment.ContentBoxRect = LayoutRect(LayoutPoint {}, geometry.ContentBoxSize());
            markerFragment.MarkerText = utf8_string(_tree.MarkerText(box));
            fragment.Children.push_back(krys::move(markerFragment));
          }
          else if (displayBox.IsAtomicInlineBox())
          {
            // An atomic inline-level box's own fragment goes where the line put it, with its content.
            if (auto it = _inlineContentLayouts.find(&displayBox.LayoutBox());
                it != _inlineContentLayouts.end())
            {
              auto atomicFragment = krys::move(it->second.Fragment);
              _inlineContentLayouts.erase(it);
              atomicFragment.BorderBoxRect =
                LayoutRect(item.Rect.Location(), atomicFragment.BorderBoxRect.Size());
              fragment.Children.push_back(krys::move(atomicFragment));
            }
          }
          fragment.Lines[firstLine + displayBox.LineIndex()].Items.push_back(krys::move(item));
        }

        // The floats the lines placed, where they put them in the container.
        const auto &floats = placedFloats.GetList();
        for (auto index = floatsBefore; index < floats.size(); ++index)
        {
          const auto *floatBox = floats[index].LayoutBox();
          auto it = floatBox ? _inlineContentLayouts.find(floatBox) : _inlineContentLayouts.end();
          if (it == _inlineContentLayouts.end())
          {
            continue;
          }
          auto floatFragment = krys::move(it->second.Fragment);
          _inlineContentLayouts.erase(it);
          const auto &rect = floatFragment.BorderBoxRect;
          auto position = BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*floatBox));
          position.Move(RelativePositionOffset(floatBox->Style(), width, height));
          floatFragment.BorderBoxRect = LayoutRect(position, rect.Size());
          fragment.Children.push_back(krys::move(floatFragment));
        }

        // The absolutely positioned boxes in the lines, at the static positions the lines gave them.
        AddOutOfFlowPlaceholders(container, fragment);
        return laidOut;
      }

      /// @brief Adds a fragment at the static position the inline formatting context gave each absolutely
      /// positioned box in @p container's inline content to @p fragment, for its containing block to place.
      void AddOutOfFlowPlaceholders(const ElementBox &container, BoxFragment &fragment) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *childBox = DynamicDowncast<ElementBox>(*child);
          if (!childBox || childBox->IsFloatingPositioned())
          {
            continue;
          }
          if (!childBox->IsOutOfFlowPositioned())
          {
            if (childBox->IsInlineBox())
            {
              AddOutOfFlowPlaceholders(*childBox, fragment);
            }
            continue;
          }
          BoxFragment placeholder;
          placeholder.GeneratingBox = ShareCheckedPtr<const Box>(childBox);
          placeholder.BorderBoxRect =
            LayoutRect(BoxGeometry::BorderBoxTopLeft(_layoutState->GeometryForBox(*childBox)), LayoutSize {});
          fragment.Children.push_back(krys::move(placeholder));
        }
      }

      /// @brief Places the absolutely positioned boxes whose containing block is @p containingBlock, whose
      /// fragment is @p fragment, in its padding box @p paddingBox (from its border box's top left),
      /// replacing the fragments at their static positions.
      void PlaceOutOfFlowBoxes(const ElementBox &containingBlock, BoxFragment &fragment,
                               const LayoutRect &paddingBox) noexcept
      {
        PlaceOutOfFlowBoxesUnder(containingBlock, fragment, LayoutPoint {}, paddingBox);
      }

      void PlaceOutOfFlowBoxesUnder(const ElementBox &containingBlock, BoxFragment &parent,
                                    LayoutPoint parentOffset, const LayoutRect &paddingBox) noexcept
      {
        for (auto &child : parent.Children)
        {
          const auto &childBox = Downcast<ElementBox>(*child.GeneratingBox);
          if (childBox.IsOutOfFlowPositioned() && &OutOfFlowContainingBlock(childBox) == &containingBlock)
          {
            auto staticPosition = LayoutPoint(parentOffset.X() + child.BorderBoxRect.X() - paddingBox.X(),
                                              parentOffset.Y() + child.BorderBoxRect.Y() - paddingBox.Y());
            child = LayoutOutOfFlowBox(childBox, paddingBox.Size(), staticPosition);
            child.BorderBoxRect.Move(paddingBox.X() - parentOffset.X(), paddingBox.Y() - parentOffset.Y());
          }
          auto childOffset = parentOffset;
          childOffset.MoveBy(child.BorderBoxRect.Location());
          PlaceOutOfFlowBoxesUnder(containingBlock, child, childOffset, paddingBox);
        }
      }

      /// @brief Lays out an absolutely positioned box in a containing block of @p containingBlockSize, from
      /// its insets, or else its static position @p staticPosition there. Its fragment comes back at its
      /// border box's position from the containing block's top left.
      /// @see https://www.w3.org/TR/CSS2/visudet.html#abs-non-replaced-width
      /// @see https://www.w3.org/TR/CSS2/visudet.html#abs-non-replaced-height
      KRYS_NODISCARD BoxFragment LayoutOutOfFlowBox(const ElementBox &box, LayoutSize containingBlockSize,
                                                    LayoutPoint staticPosition) noexcept
      {
        const auto &style = box.Style();
        auto containingBlockWidth = containingBlockSize.Width();
        auto containingBlockHeight = containingBlockSize.Height();
        auto edges = ResolveBlockLayoutBoxEdges(style, containingBlockWidth);
        const auto &margin = edges.Margin;
        auto horizontalBorderAndPadding = edges.HorizontalBorderAndPadding();
        auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
        auto left = BlockLayoutInset(style.Left(), containingBlockWidth, style);
        auto right = BlockLayoutInset(style.Right(), containingBlockWidth, style);
        auto top = BlockLayoutInset(style.Top(), containingBlockHeight, style);
        auto bottom = BlockLayoutInset(style.Bottom(), containingBlockHeight, style);

        // Horizontally: left + margin-left + border box + margin-right + right fill the containing block,
        // with what's auto solved for. Auto margins are 0 unless left, width and right are all given; an auto
        // width shrinks to fit; and left takes the static position if right is auto too. Over-constrained,
        // right is ignored.
        struct Horizontal
        {
          LayoutUnit Left;
          LayoutUnit Width;
          LayoutUnit MarginLeft;
        };

        auto shrinkToFit = [&](LayoutUnit available)
        {
          auto intrinsic = ContentIntrinsicWidths(box);
          return std::min(std::max(intrinsic.Minimum, available), intrinsic.Maximum);
        };
        auto solveHorizontal = [&](Maybe<LayoutUnit> width) -> Horizontal
        {
          auto rest = containingBlockWidth - margin.Left - margin.Right - horizontalBorderAndPadding;
          if (left && width && right)
          {
            auto remaining = containingBlockWidth - *left - *width - *right - horizontalBorderAndPadding;
            auto marginLeft = margin.Left;
            if (style.MarginLeft().IsAuto() && style.MarginRight().IsAuto())
            {
              marginLeft = std::max(0_lu, remaining / 2);
            }
            else if (style.MarginLeft().IsAuto())
            {
              marginLeft = remaining - margin.Right;
            }
            return {*left, *width, marginLeft};
          }
          if (!left && !right)
          {
            return {staticPosition.X(), width ? *width : shrinkToFit(rest - staticPosition.X()), margin.Left};
          }
          if (!width)
          {
            auto usedWidth = !left    ? shrinkToFit(rest - *right)
                             : !right ? shrinkToFit(rest - *left)
                                      : std::max(0_lu, rest - *left - *right);
            return {left ? *left : rest - *right - usedWidth, usedWidth, margin.Left};
          }
          return {left ? *left : rest - *right - *width, *width, margin.Left};
        };
        // A replaced box's width and height are its replaced size's, as if specified.
        // @see https://www.w3.org/TR/CSS2/visudet.html#abs-replaced-width
        auto replacedSize =
          box.IsReplacedBox()
            ? Maybe<LayoutSize>(ReplacedContentSize(box, containingBlockWidth, containingBlockHeight, edges))
            : null;
        auto horizontal =
          solveHorizontal(replacedSize ? Maybe<LayoutUnit>(replacedSize->Width())
                                       : BlockLayoutContentSize(style.Width(), containingBlockWidth,
                                                                horizontalBorderAndPadding, style));
        if (auto maximum = BlockLayoutContentSize(style.MaxWidth(), containingBlockWidth,
                                                  horizontalBorderAndPadding, style);
            maximum && horizontal.Width > *maximum)
        {
          horizontal = solveHorizontal(maximum);
        }
        if (auto minimum = BlockLayoutContentSize(style.MinWidth(), containingBlockWidth,
                                                  horizontalBorderAndPadding, style);
            minimum && horizontal.Width < *minimum)
        {
          horizontal = solveHorizontal(minimum);
        }

        // Vertically the same, except that an auto height is the content's, and top takes the static position
        // if bottom is auto too. Given top and bottom, an auto height fills what's between, within min and
        // max.
        auto minHeight =
          BlockLayoutContentSize(style.MinHeight(), containingBlockHeight, verticalBorderAndPadding, style);
        auto maxHeight =
          BlockLayoutContentSize(style.MaxHeight(), containingBlockHeight, verticalBorderAndPadding, style);
        auto height = replacedSize ? Maybe<LayoutUnit>(replacedSize->Height())
                                   : BlockLayoutContentSize(style.Height(), containingBlockHeight,
                                                            verticalBorderAndPadding, style);
        auto contentHeight = Maybe<LayoutUnit> {};
        if (replacedSize)
        {
          contentHeight = height;
        }
        else if (height)
        {
          height = BlockLayoutClamp(*height, minHeight, maxHeight);
          contentHeight = height;
        }
        else if (top && bottom)
        {
          auto fill = std::max(0_lu, containingBlockHeight - *top - *bottom - margin.Top - margin.Bottom
                                       - verticalBorderAndPadding);
          contentHeight = BlockLayoutClamp(fill, minHeight, maxHeight);
          if (*contentHeight != fill)
          {
            height = contentHeight;
          }
        }

        // It establishes a block formatting context, or is replaced, so it places no floats in its parent's.
        auto unusedFloats = CreateUnique<PlacedFloats>(BlockFormattingContextRootOf(box));
        auto laidOut = LayoutBlockBox(box, containingBlockWidth, containingBlockHeight, 0_lu, 0_lu,
                                      *unusedFloats, null, horizontal.Width, contentHeight);
        auto borderBoxHeight = laidOut.Fragment.BorderBoxRect.Height();
        auto borderBoxTop = 0_lu;
        if (top && bottom && height)
        {
          auto remaining = containingBlockHeight - *top - *bottom - borderBoxHeight;
          auto marginTop = margin.Top;
          if (style.MarginTop().IsAuto() && style.MarginBottom().IsAuto())
          {
            marginTop = remaining / 2;
          }
          else if (style.MarginTop().IsAuto())
          {
            marginTop = remaining - margin.Bottom;
          }
          borderBoxTop = *top + marginTop;
        }
        else if (top)
        {
          borderBoxTop = *top + margin.Top;
        }
        else if (bottom)
        {
          borderBoxTop = containingBlockHeight - *bottom - margin.Bottom - borderBoxHeight;
        }
        else
        {
          borderBoxTop = staticPosition.Y() + margin.Top;
        }
        laidOut.Fragment.BorderBoxRect = LayoutRect(horizontal.Left + horizontal.MarginLeft, borderBoxTop,
                                                    laidOut.Fragment.BorderBoxRect.Width(), borderBoxHeight);
        return krys::move(laidOut.Fragment);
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

      /// @brief Gives the atomic inline-level boxes and floats in @p container's inline content one of their
      /// intrinsic widths, @p width, for the inline formatting context to measure the content with.
      void SetAtomicInlineBoxIntrinsicWidths(const ElementBox &container,
                                             LayoutUnit IntrinsicWidths::*width) noexcept
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          auto *childBox = DynamicDowncast<ElementBox>(*child);
          if (!childBox)
          {
            continue;
          }
          if (childBox->IsInlineBox())
          {
            SetAtomicInlineBoxIntrinsicWidths(*childBox, width);
            continue;
          }
          if ((!childBox->IsAtomicInlineBox() && !childBox->IsFloatingPositioned())
              || childBox->IsListMarkerBox())
          {
            continue;
          }
          auto &geometry = _layoutState->EnsureGeometryForBox(*childBox);
          auto borderAndPadding =
            ResolveBlockLayoutBoxEdges(childBox->Style(), 0_lu).HorizontalBorderAndPadding();
          geometry.SetContentBoxWidth(
            std::max(0_lu, BorderBoxIntrinsicWidths(*childBox).*width - borderAndPadding));
          geometry.SetContentBoxHeight(0_lu);
        }
      }

      /// @brief @p box's minimum and maximum content widths.
      KRYS_NODISCARD IntrinsicWidths ContentIntrinsicWidths(const ElementBox &box) noexcept
      {
        auto widths = IntrinsicWidths {};
        if (box.IsReplacedBox())
        {
          auto width =
            ReplacedContentSize(box, 0_lu, null, ResolveBlockLayoutBoxEdges(box.Style(), 0_lu)).Width();
          return {width, width};
        }
        if (HasInlineContent(box))
        {
          // Percentages of the inline boxes' margins and padding don't count. The floats in the content are
          // measured in the container before it's sized, so it has no width yet.
          SetInlineBoxGeometries(box, 0_lu);
          _layoutState->EnsureGeometryForBox(box).SetContentBoxWidth(0_lu);
          const auto &blockFormattingContextRoot = BlockFormattingContextRootOf(box);
          // The atomic inline-level boxes and floats are as wide as their minimum widths for the minimum,
          // and their maximum widths for the maximum. Each measurement places the floats afresh.
          auto measure = [&](LayoutUnit IntrinsicWidths::*width, auto measurement)
          {
            SetAtomicInlineBoxIntrinsicWidths(box, width);
            auto placedFloats = CreateUnique<PlacedFloats>(blockFormattingContextRoot);
            auto parentBlockLayoutState = BlockLayoutState {*placedFloats, {}};
            auto inlineFormattingContext =
              InlineFormattingContext {box, *_layoutState, parentBlockLayoutState};
            return (inlineFormattingContext.*measurement)(nullptr);
          };
          auto minimum = measure(&IntrinsicWidths::Minimum, &InlineFormattingContext::MinimumContentSize);
          auto maximum = measure(&IntrinsicWidths::Maximum, &InlineFormattingContext::MaximumContentSize);
          return {std::min(minimum, maximum), maximum};
        }
        // Floats in a row sit side by side, so their widths add up, on each side, until a box that clears
        // them or a block box below them.
        auto leftFloatsWidth = 0_lu;
        auto rightFloatsWidth = 0_lu;
        for (auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          const auto &childBox = Downcast<ElementBox>(*child);
          if (childBox.IsOutOfFlowPositioned())
          {
            continue;
          }
          const auto &childStyle = childBox.Style();
          auto isFloat = childBox.IsFloatingPositioned();
          // Text flows around the floats beside it, so an anonymous block's inline content avoids them as a
          // block formatting context root does.
          auto avoidsFloats =
            !isFloat && (AvoidsFloats(childBox) || (childBox.IsAnonymous() && HasInlineContent(childBox)));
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
