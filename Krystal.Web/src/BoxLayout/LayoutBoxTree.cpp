#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/SVG/SVGLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"

namespace krys::web::layout
{
  namespace
  {
    /// @brief Whether the viewport has a scrollbar along an axis: never, always, or if the document
    /// overflows it.
    enum class ViewportScrollbarMode : uint8
    {
      Off,
      On,
      Auto,
    };

    consteval ViewportScrollbarMode MaxEnumValue(ViewportScrollbarMode) noexcept
    {
      return ViewportScrollbarMode::Auto;
    }

    /// @brief The viewport's scrollbar mode for @p overflow, the overflow propagated to it along an axis. A
    /// page that's scaled up still scrolls to what that pushes out of the view.
    KRYS_NODISCARD ViewportScrollbarMode ViewportScrollbarModeFor(css::computed::Overflow overflow,
                                                                  float pageScale) noexcept
    {
      switch (overflow)
      {
        case css::computed::Overflow::Hidden:
        case css::computed::Overflow::Clip:
          return pageScale > 1 ? ViewportScrollbarMode::Auto : ViewportScrollbarMode::Off;
        case css::computed::Overflow::Scroll: return ViewportScrollbarMode::On;
        default:                              return ViewportScrollbarMode::Auto;
      }
    }

    /// @brief The box whose overflow is the viewport's: the body's if it's propagated, or else the root
    /// element's; null without a root element.
    /// @see https://drafts.csswg.org/css-overflow-3/#overflow-propagation
    KRYS_NODISCARD const Box *ViewportOverflowBox(const BoxTree &tree) noexcept
    {
      const auto *root = tree.Root().FirstChild();
      if (!root || !root->IsDocumentBox())
      {
        return nullptr;
      }
      for (const auto *child = Downcast<ElementBox>(*root).FirstChild(); child; child = child->NextSibling())
      {
        if (child->PropagatesOverflowToViewport())
        {
          return child;
        }
      }
      return root;
    }
  }

  LayoutUnit MaxContentWidthOf(const BoxTree &tree, const ElementBox &box) noexcept
  {
    return BoxLayout(tree, tree.Root(), LayoutState::Type::Secondary).MaxContentWidth(box);
  }

  BoxFragment LayoutBoxTree(const BoxTree &tree, LayoutSize viewportSize, float pageScale) noexcept
  {
    // The viewport's scrollbars, as the render tree's frame view picks them: from the overflow propagated to
    // it, and for auto, from whether the document overflows what's left of it. The first layout makes room
    // for a vertical scrollbar, as most pages are taller than they are wide; then the scrollbars change,
    // with a layout each time, at most three times. Classic scrollbars take room from the initial
    // containing block, from the root element's `scrollbar-width`; overlay ones take none.
    const auto *overflowBox = ViewportOverflowBox(tree);
    auto horizontalMode = overflowBox ? ViewportScrollbarModeFor(overflowBox->Style().OverflowX(), pageScale)
                                      : ViewportScrollbarMode::Auto;
    auto verticalMode = overflowBox ? ViewportScrollbarModeFor(overflowBox->Style().OverflowY(), pageScale)
                                    : ViewportScrollbarMode::Auto;
    const auto *root = tree.Root().FirstChild();
    auto thickness = root && root->IsDocumentBox() ? BlockLayoutScrollbarThickness(root->Style())
                                                   : LayoutUnit(ScrollbarTheme::Theme().ScrollbarThickness());
    auto takesRoom = !ScrollbarTheme::Theme().UsesOverlayScrollbars();
    auto onLeft =
      root && root->IsDocumentBox() && css::computed::ShouldPlaceVerticalScrollbarOnLeft(root->Style());
    // The root's `scrollbar-gutter` keeps a vertical scrollbar's room without it, or as much on both sides.
    // @see https://drafts.csswg.org/css-overflow-3/#scrollbar-gutter-property
    auto keepsGutter = takesRoom && root && root->IsDocumentBox() && !root->Style().ScrollbarGutter().IsAuto()
                       && root->Style().GetWritingMode().IsHorizontal();
    auto onBothEdges = keepsGutter && root->Style().ScrollbarGutter().IsStableBothEdges();
    // If it had none last time, it goes on without, as long as it fits: most changes leave it as high.
    auto vertical = verticalMode == ViewportScrollbarMode::On
                    || (verticalMode == ViewportScrollbarMode::Auto && !tree.HadNoVerticalScrollbar());
    // If it needed both last time, it starts with them: unlike with one or none, it comes out the same.
    const auto startsWithBoth =
      horizontalMode == ViewportScrollbarMode::Auto && vertical && takesRoom && tree.HadBothScrollbars();
    auto horizontal = horizontalMode == ViewportScrollbarMode::On || startsWithBoth;
    // One layout for every pass: boxes keep the layout state they're laid out in, and scroll containers the
    // scrollbars they had, as the render tree's do.
    auto layout = CreateUnique<BoxLayout>(tree, tree.Root());
    layout->SetLaysOutPage(startsWithBoth);
    layout->ReserveTables();
    BoxFragment fragment;
    for (auto pass = 0;; ++pass)
    {
      auto room =
        LayoutSize((vertical && takesRoom) || keepsGutter ? (onBothEdges ? thickness * 2 : thickness) : 0_lu,
                   horizontal && takesRoom ? thickness : 0_lu);
      fragment = layout->Layout(tree.Root(), viewportSize - room, viewportSize - room);
      auto overflow = fragment.ScrollableOverflow;
      overflow.Scale(pageScale);
      auto document = SnappedRectI(overflow).Size();
      auto visible = SnappedRectI(LayoutRect(LayoutPoint {}, viewportSize - room)).Size();
      auto full = SnappedRectI(LayoutRect(LayoutPoint {}, viewportSize)).Size();
      auto newHorizontal = horizontalMode == ViewportScrollbarMode::Auto
                             ? document.Width() > visible.Width()
                             : horizontalMode == ViewportScrollbarMode::On;
      auto newVertical = verticalMode == ViewportScrollbarMode::Auto
                           ? document.Height() > visible.Height()
                           : verticalMode == ViewportScrollbarMode::On;
      if (takesRoom)
      {
        // A document that fits without them has none, but one that's always there takes its room all the
        // same; once one goes, the other doesn't come.
        const auto keepsVerticalRoom = keepsGutter || verticalMode == ViewportScrollbarMode::On;
        const auto keepsHorizontalRoom = horizontalMode == ViewportScrollbarMode::On;
        if (!pass && document.Width() <= (keepsVerticalRoom ? visible : full).Width()
            && document.Height() <= (keepsHorizontalRoom ? visible : full).Height())
        {
          newHorizontal = horizontalMode == ViewportScrollbarMode::On;
          newVertical = verticalMode == ViewportScrollbarMode::On;
        }
        if (!newHorizontal && horizontal && verticalMode != ViewportScrollbarMode::On && !vertical)
        {
          newVertical = false;
        }
        if (!newVertical && vertical && horizontalMode != ViewportScrollbarMode::On && !horizontal)
        {
          newHorizontal = false;
        }
      }
      // It would have had another layout, which has room for the scrollbars that this found in it.
      auto changed = newHorizontal != horizontal || newVertical != vertical
                     || (startsWithBoth && !pass && layout->HasOutdatedWidths());
      const auto hadVertical = vertical;
      horizontal = newHorizontal;
      vertical = newVertical;
      if (!changed || !takesRoom || pass == 3)
      {
        fragment.HasVerticalScrollbar = vertical;
        fragment.HasHorizontalScrollbar = horizontal;
        auto side = onBothEdges ? thickness : room.Width();
        fragment.ScrollbarSpace = {0_lu, onLeft && !onBothEdges ? 0_lu : side, room.Height(),
                                   onLeft || onBothEdges ? side : 0_lu};
        break;
      }
      // As wide, most of it comes out the same. Otherwise the last frame's may be what fits.
      if (vertical == hadVertical)
      {
        tree.TakeForNextPass(fragment);
      }
    }
    layout->NoteTableSizes();
    LayOutSVGContents(fragment, tree);
    return fragment;
  }

  BoxFragment LayoutForeignContent(const BoxTree &tree, const InitialContainingBlock &root, LayoutSize size,
                                   LayoutSize viewportSize) noexcept
  {
    // Its boxes may be those it was laid out with before.
    const_cast<InitialContainingBlock &>(root).ForgetLayout();
    return CreateUnique<BoxLayout>(tree, root)->Layout(root, size, viewportSize);
  }

  BoxFragment LayoutSVGTextLines(const BoxTree &tree, const InitialContainingBlock &root,
                                 LayoutUnit inlineSize, TextChunkStarts chunkStarts) noexcept
  {
    auto layout = CreateUnique<BoxLayout>(tree, root, LayoutState::Type::Secondary);
    if (!chunkStarts.empty())
    {
      layout->SetTextChunkStarts(Downcast<ElementBox>(*root.FirstChild()), krys::move(chunkStarts));
    }
    auto size = LayoutSize(inlineSize, inlineSize);
    auto fragment = layout->Layout(root, size, size);
    return krys::move(fragment.Children.front());
  }

  void ApplyStickyPositions(BoxFragment &root, const Func<LayoutSize(const Box &)> &scrollOffset,
                            const Maybe<LayoutRect> &viewport) noexcept
  {
    StickyAncestors ancestors;
    ApplyStickyOffsets(root, root.BorderBoxRect, ancestors, viewport.value_or(root.BorderBoxRect),
                       scrollOffset);
  }

  LayoutSize BoxRelativePositionOffset(const Box &box, LayoutUnit containingBlockWidth,
                                       Maybe<LayoutUnit> containingBlockHeight) noexcept
  {
    return RelativePositionOffset(box, containingBlockWidth, containingBlockHeight);
  }
}
