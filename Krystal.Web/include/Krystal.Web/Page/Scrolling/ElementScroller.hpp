#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarGeometry.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollableArea.hpp"

namespace krys::web
{
  class Element;
  class RenderLayerScrollableArea;
  class ScrollAnchoringController;
  struct ScrollRectToVisibleOptions;

  /// @brief Scrolls an element's box, as its box layout has it. The element owns it and keeps the position.
  class ElementScroller final : public ScrollableArea
  {
    KRYS_NON_COPY_MOVABLE(ElementScroller);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(ElementScroller);

  private:
    Element &_element;
    ScrollNode _node;
    /// @brief The tree `_node` is from.
    uint64 _treeId {0};
    /// @brief The zoom it was last laid out with, which its scroll position is in.
    Maybe<float> _zoom;
    painting::FragmentScrollbarRects _scrollbarRects;
    RefPtr<Scrollbar> _horizontalScrollbar;
    RefPtr<Scrollbar> _verticalScrollbar;
    UniquePtr<ScrollAnchoringController> _scrollAnchoringController;

  public:
    explicit ElementScroller(Element &element) noexcept;

    ~ElementScroller() noexcept override;

    KRYS_NODISCARD bool IsElementScroller() const noexcept override
    {
      return true;
    }

    /// @brief The element whose box it scrolls.
    KRYS_NODISCARD Element &ScrolledElement() const noexcept
    {
      return _element;
    }

    KRYS_NODISCARD ScrollAnchoringController *GetScrollAnchoringController() const noexcept override
    {
      return _scrollAnchoringController.get();
    }

    /// @brief Takes its limits and snap positions from @p node, its element's in @p tree.
    void TakeLayout(const ScrollNode &node, const ScrollTree &tree) noexcept;

    /// @brief Scrolls to @p position, or as near as @p options lets it: at once or smoothly.
    /// @return Where that takes it.
    /// @see https://drafts.csswg.org/cssom-view/#perform-a-scroll
    ScrollPosition ScrollToPosition(const ScrollPosition &position,
                                    const ScrollPositionChangeOptions &options) noexcept;

    /// @brief Scrolls @p rect, in the document, to where @p options wants it in the scrollport.
    /// @return Where it is then, with the scroll padding around it, for the next scroller out to do the same.
    /// @see https://drafts.csswg.org/cssom-view/#scroll-an-element-into-view
    KRYS_NODISCARD LayoutRect ScrollRectToVisible(const LayoutRect &rect,
                                                  const ScrollRectToVisibleOptions &options) noexcept;

    /// @brief Scrolls by @p delta as far as it goes, without snapping, as more is to come.
    /// @return What's left of it.
    KRYS_NODISCARD SizeI PanBy(const SizeI &delta) noexcept;

    /// @brief Whether an autoscroll may scroll it: what the user can scroll, or edit.
    KRYS_NODISCARD bool CanAutoscroll() const noexcept;

    KRYS_NODISCARD ScrollPosition GetScrollPosition() const noexcept override;

    KRYS_NODISCARD SizeI VisibleSize() const noexcept override;

    KRYS_NODISCARD SizeI ContentsSize() const noexcept override;

    KRYS_NODISCARD SizeI ReachableTotalContentsSize() const noexcept override;

    KRYS_NODISCARD bool IsScrollableOrRubberbandable() const noexcept override;

    KRYS_NODISCARD bool ScrollAnimatorEnabled() const noexcept override;

    KRYS_NODISCARD Scrollbar *HorizontalScrollbar() const noexcept override;

    KRYS_NODISCARD Scrollbar *VerticalScrollbar() const noexcept override;

    KRYS_NODISCARD ScrollbarWidth ScrollbarWidthStyle() const noexcept override;

    KRYS_NODISCARD Maybe<ScrollbarColor> ScrollbarColorStyle() const noexcept override;

    KRYS_NODISCARD bool UseDarkAppearanceForScrollbars() const noexcept override;

    void InvalidateScrollbar(Scrollbar &scrollbar, const RectI &rect) noexcept override;

    KRYS_NODISCARD PointI ConvertFromContainingViewToScrollbar(
      const Scrollbar &scrollbar, const PointI &parentPoint) const noexcept override;

    KRYS_NODISCARD bool IsScrollCornerVisible() const noexcept override;

    KRYS_NODISCARD RectI ScrollCornerRect() const noexcept override;

    KRYS_NODISCARD ScrollableArea *EnclosingScrollableArea() const noexcept override;

    KRYS_NODISCARD bool ShouldPlaceVerticalScrollbarOnLeft() const noexcept override;

    KRYS_NODISCARD OverscrollBehavior HorizontalOverscrollBehavior() const noexcept override;

    KRYS_NODISCARD OverscrollBehavior VerticalOverscrollBehavior() const noexcept override;

    void RegisterForAnimatedScroll() noexcept override;

    void ScrollDidEnd() noexcept override;

    void UpdateAnchorPositionedAfterScroll() noexcept override;

  private:
    void SetScrollOffset(const ScrollOffset &offset) noexcept override;

    /// @brief Finds where it snaps, once it has a new layout.
    void UpdateSnapPositions() noexcept;

    /// @brief Whether it can be scrolled each way by the user: its content overflows, and isn't just hidden.
    KRYS_NODISCARD bool UserScrollsHorizontally() const noexcept;

    KRYS_NODISCARD bool UserScrollsVertically() const noexcept;

    /// @brief Adds the scrollbars its new layout has, takes away those it hasn't, and sizes them.
    void UpdateScrollbars() noexcept;

    /// @brief Makes there be a scrollbar at @p rect, in @p scrollbar, or none if that's empty.
    void UpdateScrollbar(RefPtr<Scrollbar> &scrollbar, ScrollbarOrientation orientation, const RectI &rect,
                         int32 visibleSize, int32 contentsSize, int32 pageSize) noexcept;

    /// @brief The render tree's for the same box, which repaints it.
    KRYS_NODISCARD RenderLayerScrollableArea *LayerScroller() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::ElementScroller)
  KRYS_NODISCARD static bool IsType(const krys::web::ScrollableArea &area) noexcept
  {
    return area.IsElementScroller();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
