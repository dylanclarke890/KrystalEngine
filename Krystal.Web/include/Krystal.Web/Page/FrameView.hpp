#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Region.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/ScrollbarGutter.hpp"
#include "Krystal.Web/DOM/Nodes/ContainerNode.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Page/ChangedArea.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Painting/PaintPhase.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollableArea.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"

namespace krys::web::painting
{
  class FragmentPieceRecorder;
  class FragmentPlacement;
  struct PaintedPart;
}

namespace krys::web::layout
{
  class BoxTree;
}

namespace krys::web
{
  class Frame;
  class ElementScroller;
  class FragmentLayers;
  class HTMLCanvasElement;
  class FrameFragments;
  class ScrollTree;
  class HitTestResult;
  class HitTestRequest;
  class HitTestLocation;
  class PausedImages;
  class GraphicsContext;
  class GraphicsLayer;
  class FrameView;
  class RenderView;

  /// @brief While it lives, changes to a view's contents size don't scroll it or change its scrollbars, as
  /// while an edit command runs; they catch up when the last such scope ends.
  class ProhibitScrollingWhenChangingContentSizeForScope
  {
    KRYS_NON_COPY_MOVABLE(ProhibitScrollingWhenChangingContentSizeForScope);

  private:
    // Through its scrollable area, as the view itself has two weak pointer bases.
    WeakPtr<ScrollableArea> _view;

  public:
    explicit ProhibitScrollingWhenChangingContentSizeForScope(FrameView &view) noexcept;

    ~ProhibitScrollingWhenChangingContentSizeForScope() noexcept;
  };

  /// @brief The view a frame's document is laid out in: its frame rect, the size content is laid out at, the
  /// media type, the sizes viewport units resolve against, the layout context, and its scroll
  /// position within the document (the scrolling half of a scroll view).
  /// @note FIXME: No obscured insets, visual viewport or auto-sizing, and views
  /// aren't widgets in a widget tree (there's no `Widget` or `ScrollView`): the visible content is the frame
  /// rect's size, less its scrollbars, at the scroll position.
  /// @brief Painted contents that moved: the pixels in `Rect` (in the view's coordinates) move by `Delta`,
  /// and what moves out of it is gone.
  struct ScrolledContents
  {
    SizeI Delta;
    RectI Rect;
  };

  class FrameView final : public RefCounted<FrameView>,
                          public CanMakeWeakPtr<FrameView>,
                          public ScrollableArea
  {
    friend class ProhibitScrollingWhenChangingContentSizeForScope;
    KRYS_NON_COPY_MOVABLE(FrameView);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(FrameView);

  public:
    /// @brief How the user scrolled a view: themselves, or by something they did (moving the selection).
    enum class UserScrollType : uint8
    {
      Explicit,
      Implicit,
    };

    struct OverrideViewportSize
    {
      Maybe<float> Width;
      Maybe<float> Height;

      friend bool operator==(const OverrideViewportSize &, const OverrideViewportSize &) = default;
    };

  private:
    WeakPtr<web::Frame> _frame;
    RectI _frameRect;
    SizeI _fixedLayoutSize;
    bool _useFixedLayout {false};
    bool _hasFlippedBlockRenderers {false};
    CSSOMStringAtom _mediaType;
    Maybe<OverrideViewportSize> _defaultViewportSizeOverride;
    Maybe<OverrideViewportSize> _smallViewportSizeOverride;
    Maybe<OverrideViewportSize> _largeViewportSizeOverride;
    FrameViewLayoutContext _layoutContext;
    /// @brief The document's box layout, if it's what is painted and hasn't changed since.
    UniquePtr<FrameFragments> _fragments;
    /// @brief The boxes of the last one, while there's none: the next takes those that haven't changed.
    UniquePtr<layout::BoxTree> _previousBoxes;
    /// @brief Whether styles have changed since it was made. If it holds for them, only its boxes' styles are
    /// brought up to date.
    bool _fragmentsNeedStyles {false};
    /// @brief What of the fragments hasn't been painted since it changed.
    ChangedArea _changedArea;
    /// @brief What the fragments are painted into, once the host has asked for it.
    UniquePtr<FragmentLayers> _fragmentLayers;
    /// @brief The same with what `content-visibility` skips laid out, once something in that is measured.
    UniquePtr<FrameFragments> _measuredFragments;

    UniquePtr<PausedImages> _pausedImages;
    bool _measuresSkippedContent {false};
    bool _isBuildingFragments {false};
    EnumSet<PaintBehavior> _paintBehavior;
    Colour _baseBackgroundColor {Colour::white};
    RefPtr<Node> _subtreeToPaint;
    bool _isPainting {false};
    bool _isTransparent {false};
    ScrollPosition _scrollPosition;
    Maybe<PointI> _panScrollIconPosition;
    /// @brief What needs painting again, in the view's coordinates, since the host last took it.
    Region _damage;
    /// @brief The painted contents the host moves before it paints the damage, as scrolling moved them.
    Maybe<ScrolledContents> _scrolledContents;
    // The root background's painting area while the view paints it under its scrollbars.
    Maybe<RectI> _extendedBackgroundRect;
    /// @brief Renderers that paint a background fixed to the viewport (`background-attachment: fixed`): the
    /// contents can't be moved when the view scrolls. Keyed by address; renderers remove themselves.
    HashSet<const RenderElement *> _slowRepaintObjects;
    /// @brief The areas with a smooth scroll to service.
    List<WeakPtr<ScrollableArea>> _scrollableAreasForAnimatedScroll;
    /// @brief The elements that have scrollers, which each layout has new limits for.
    SmallList<WeakPtr<Element>, 8> _elementsWithScrollers;
    /// @brief Renderers fixed or sticky to the viewport, which stay put when the contents move. Keyed by
    /// address; renderers remove themselves.
    HashSet<const RenderLayerModelObject *> _viewportConstrainedObjects;
    Timer _delayedScrollToFocusedElementTimer;
    SelectionRevealMode _selectionRevealModeForFocusedElement {SelectionRevealMode::DoNotReveal};
    bool _shouldScrollToFocusedElement {false};
    /// @brief The node the view keeps in view as layout changes (the fragment's target, or the document for
    /// the top), until the view scrolls otherwise.
    WeakPtr<ContainerNode> _maintainScrollPositionAnchor;
    WeakPtr<ContainerNode> _scheduledMaintainScrollPositionAnchor;
    bool _scheduledToScrollToAnchor {false};
    /// @brief How the user last scrolled the view, if they did.
    SizeI _contentsSize;
    bool _inUpdateScrollbars {false};
    uint32 _prohibitsScrollingWhenChangingContentSizeCount {0};
    // The scrollbars catch up after the next layout (a prohibiting scope ended while one was due).
    bool _needsDeferredScrollbarsUpdate {false};
    /// @brief Whether the scrollbars are kept as they are, unpainted, while a document loads.
    bool _scrollbarsSuppressed {false};
    /// @brief The boxes' and list boxes' scrollable areas that can scroll or have scrollbars.
    HashSet<ScrollableArea *> _scrollableAreas;
    /// @brief The scrollable areas whose scroll anchors are adjusted for after the next layout.
    HashSet<ScrollableArea *> _scrollableAreasNeedingScrollAnchoringUpdate;
    /// @brief The scrollable areas whose scroll anchors are still to be chosen.
    HashSet<ScrollableArea *> _scrollableAreasNeedingAnchorChoice;
    UniquePtr<ScrollAnchoringController> _scrollAnchoringController;
    RefPtr<Scrollbar> _horizontalScrollbar;
    RefPtr<Scrollbar> _verticalScrollbar;
    ScrollbarMode _horizontalScrollbarMode {ScrollbarMode::Auto};
    ScrollbarMode _verticalScrollbarMode {ScrollbarMode::Auto};
    bool _horizontalScrollbarLock {false};
    bool _verticalScrollbarLock {false};
    bool _canHaveScrollbars {true};
    uint32 _updateScrollbarsPass {0};
    bool _selfVisible {false};
    SizeI _lastUsedSizeForLayout;
    /// @brief The viewport's size and zoom when `resize` was last scheduled, or at the first layout.
    SizeI _lastViewportSize;
    float _lastUsedZoomFactor {1};
    float _lastFrameScaleFactor {1};

    explicit FrameView(web::Frame &frame) noexcept;

  public:
    ~FrameView() noexcept override;

    KRYS_NODISCARD static Ref<FrameView> Create(web::Frame &frame) noexcept;

    KRYS_NODISCARD static Ref<FrameView> Create(web::Frame &frame, const SizeI &initialSize) noexcept;

    KRYS_NODISCARD web::Frame &Frame() const noexcept;

    /// @brief The render view of the frame's document, if it has one.
    KRYS_NODISCARD const RenderView *GetRenderView() const noexcept;

    /// @brief Shows the view; a view starts shown when its page is visible, and the page shows and hides its
    /// main frame's view with it.
    void Show() noexcept;

    /// @brief Hides the view, as Show shows it.
    void Hide() noexcept;

    /// @brief Whether the view is actually visible.
    KRYS_NODISCARD bool IsVisible() const noexcept
    {
      return _selfVisible;
    }

    /// @brief Whether the view is off screen (hidden): its renderers count as invisible, so their animated
    /// images pause.
    KRYS_NODISCARD bool IsOffscreen() const noexcept
    {
      return !IsVisible();
    }

    KRYS_NODISCARD FrameViewLayoutContext &LayoutContext() noexcept
    {
      return _layoutContext;
    }

    KRYS_NODISCARD const FrameViewLayoutContext &LayoutContext() const noexcept
    {
      return _layoutContext;
    }

    /// @brief The view's rect in its parent's coordinates (the host's, for a top-level view).
    KRYS_NODISCARD const RectI &FrameRect() const noexcept
    {
      return _frameRect;
    }

    void SetFrameRect(const RectI &newRect) noexcept;

    KRYS_NODISCARD SizeI Size() const noexcept
    {
      return _frameRect.Size();
    }

    KRYS_NODISCARD int32 Width() const noexcept
    {
      return _frameRect.Width();
    }

    KRYS_NODISCARD int32 Height() const noexcept
    {
      return _frameRect.Height();
    }

    /// @brief Changes the frame rect's size, keeping its location.
    void Resize(const SizeI &size) noexcept;

    /// @brief The size content is laid out at: the fixed layout size if the view uses it, or else the visible
    /// content size.
    KRYS_NODISCARD SizeI GetLayoutSize() const noexcept;

    KRYS_NODISCARD int32 LayoutWidth() const noexcept
    {
      return GetLayoutSize().Width();
    }

    KRYS_NODISCARD int32 LayoutHeight() const noexcept
    {
      return GetLayoutSize().Height();
    }

    /// @brief The size content is laid out at while the view uses fixed layout (empty for the view's size).
    KRYS_NODISCARD SizeI FixedLayoutSize() const noexcept
    {
      return _fixedLayoutSize;
    }

    void SetFixedLayoutSize(const SizeI &newSize) noexcept;

    /// @brief Whether content is laid out at the fixed layout size rather than the view's.
    KRYS_NODISCARD bool UseFixedLayout() const noexcept
    {
      return _useFixedLayout;
    }

    /// @brief Whether a renderer in the view has had a flipped block direction (`vertical-rl`), so flipping
    /// must be taken into account when mapping between their coordinates.
    KRYS_NODISCARD bool HasFlippedBlockRenderers() const noexcept
    {
      return _hasFlippedBlockRenderers;
    }

    void SetHasFlippedBlockRenderers(bool b) noexcept
    {
      _hasFlippedBlockRenderers = b;
    }

    void SetUseFixedLayout(bool enable) noexcept;

    /// @brief The part of the visible content (`VisibleContentRect`, the view's size less its scrollbars at
    /// the scroll position) that isn't covered by the host's interface: all of it.
    KRYS_NODISCARD RectI UnobscuredContentRect(VisibleContentRectIncludesScrollbars scrollbarInclusion =
                                                 VisibleContentRectIncludesScrollbars::No) const noexcept;

    /// @brief The size of the visible content: the view's, less its scrollbars unless @p scrollbarInclusion
    /// says otherwise.
    KRYS_NODISCARD SizeI SizeForVisibleContent(VisibleContentRectIncludesScrollbars scrollbarInclusion =
                                                 VisibleContentRectIncludesScrollbars::No) const noexcept;

    /// @brief The document's scroll position relative to the view's origin: the scroll position (there are no
    /// headers, insets or left scrollbars).
    KRYS_NODISCARD PointI DocumentScrollPositionRelativeToViewOrigin() const noexcept
    {
      return _scrollPosition;
    }

    /// @brief The scale of the frame's content (the page's scale).
    KRYS_NODISCARD float FrameScaleFactor() const noexcept;

    /// @brief Whether the root background is painted beyond the document: only while the view paints it under
    /// its scrollbars.
    KRYS_NODISCARD bool HasExtendedBackgroundRectForPainting() const noexcept
    {
      return _extendedBackgroundRect.has_value();
    }

    /// @brief The rect the root background is painted over while it's extended; empty otherwise.
    KRYS_NODISCARD RectI ExtendedBackgroundRectForPainting() const noexcept
    {
      return _extendedBackgroundRect.value_or(RectI());
    }

#pragma region Scrolling

    void InvalidateScrollbar(Scrollbar &scrollbar, const RectI &rect) noexcept override;

    /// @brief Repaints @p rect of the scroll corner, in its layer if it has one.
    void InvalidateScrollCorner(const RectI &rect) noexcept;

    void PaintScrollCorner(GraphicsContext &context, const RectI &cornerRect) noexcept;

    KRYS_NODISCARD const HashSet<const RenderLayerModelObject *> &ViewportConstrainedObjects() const noexcept
    {
      return _viewportConstrainedObjects;
    }

#pragma region Compositing

    /// @brief Tells the compositor a style recalculation is starting.
    void WillRecalcStyle() noexcept;

    /// @brief Tells the compositor whether the view is in a window.
    void SetIsInWindow(bool isInWindow) noexcept;

    /// @brief Returns true if the flush was completed.
    bool FlushCompositingState() noexcept;

    /// @brief Whether the view's contents scroll in a composited layer (the render view's).
    KRYS_NODISCARD bool UsesCompositedScrolling() const noexcept;

    /// @brief Schedules an update of the root layer's compositing configuration (as after the view's
    /// transparency changes), if the page composites.
    void SetNeedsCompositingConfigurationUpdate() noexcept;

    void SetNeedsCompositingGeometryUpdate() noexcept;

    /// @brief Schedules an update of every layer's backing and of the layer hierarchy, if the page
    /// composites.
    void SetDescendantsNeedUpdateBackingAndHierarchyTraversal() noexcept;

    /// @brief The scrollbars' and scroll corner's composited layers, if the page composites.
    KRYS_NODISCARD GraphicsLayer *LayerForHorizontalScrollbar() const noexcept;

    KRYS_NODISCARD GraphicsLayer *LayerForVerticalScrollbar() const noexcept;

    KRYS_NODISCARD GraphicsLayer *LayerForScrollCorner() const noexcept;

    /// @brief Moves the scrollbar and scroll corner layers to where the scrollbars are.
    void PositionScrollbarLayers() noexcept;

    /// @brief Whether the view draws its own scrollbars (always: there's no host scroll view).
    KRYS_NODISCARD static bool ManagesScrollbars() noexcept
    {
      return true;
    }

    /// @brief The document's background colour (the root's and the body's, over the base background colour);
    /// invalid when there isn't enough information.
    KRYS_NODISCARD Colour DocumentBackgroundColor() const noexcept;

    /// @brief The space a scrollbar (or a gutter on both edges) takes on the left of the contents.
    KRYS_NODISCARD int32 InsetForLeftScrollbarSpace() const noexcept;

    /// @brief The root's `scrollbar-gutter`, which the view's scrollbars keep space by.
    KRYS_NODISCARD css::computed::ScrollbarGutter ScrollbarGutterStyle() const noexcept;

    /// @brief The space the vertical scrollbar takes, or a stable gutter keeps without it (none for overlay
    /// scrollbars).
    KRYS_NODISCARD int32 ScrollbarGutterWidth(bool isHorizontalWritingMode = true) const noexcept;

    /// @brief The space the scrollbars take from the content, with what a stable gutter keeps.
    KRYS_NODISCARD SizeI TotalScrollbarSpace() const noexcept;

    KRYS_NODISCARD bool IsHorizontalWritingMode() const noexcept override;

    /// @brief Where the root content layer goes in the view: offset by the scroll origin.
    KRYS_NODISCARD PointF PositionForRootContentLayer() const noexcept;

    KRYS_NODISCARD LayoutRect
      FixedScrollableAreaBoundsInflatedForScrolling(const LayoutRect &uninflatedBounds) const noexcept;

    /// @brief Updates the composited layers after a scroll, as fixed and sticky ones move.
    void UpdateCompositingLayersAfterScrolling() noexcept;

    /// @brief Tells the compositor a scrollbar came or went, so its layers follow.
    void AddedOrRemovedScrollbar() noexcept;

    /// @brief The render view, for the updates that change it (its compositor).
    KRYS_NODISCARD RenderView *GetRenderViewForUpdate() const noexcept
    {
      return const_cast<RenderView *>(GetRenderView());
    }

#pragma endregion

    KRYS_NODISCARD bool IsScrollView() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD ScrollPosition GetScrollPosition() const noexcept override
    {
      return _scrollPosition;
    }

    KRYS_NODISCARD int32 ScrollX() const noexcept
    {
      return _scrollPosition.X();
    }

    KRYS_NODISCARD int32 ScrollY() const noexcept
    {
      return _scrollPosition.Y();
    }

    /// @brief The largest scroll position: the contents' size less the visible size, and not negative.
    KRYS_NODISCARD ScrollPosition MaximumScrollPosition() const noexcept override;

    /// @brief The size of the visible content: the view's size (there are no scrollbars).
    KRYS_NODISCARD SizeI VisibleSize() const noexcept override
    {
      return SizeForVisibleContent();
    }

    /// @brief The size of the document, as of the last layout.
    KRYS_NODISCARD SizeI ContentsSize() const noexcept override
    {
      return _contentsSize;
    }

    /// @brief Sets the size of the document, and moves the scroll position back within it (unless scrolling
    /// is prohibited while the contents size changes).
    void SetContentsSize(const SizeI &newSize) noexcept;

    /// @brief Prohibits scrolling as the contents size changes until the result goes.
    KRYS_NODISCARD UniquePtr<web::ProhibitScrollingWhenChangingContentSizeForScope>
      ProhibitScrollingWhileContentSizeChanges() noexcept;

    /// @brief Updates the scrollbars after a layout, if a prohibiting scope ended while one was due.
    void HandleDeferredScrollbarsUpdate() noexcept;

    /// @brief Fits the contents size and the scroll origin to the document's rect, after a layout.
    void AdjustViewSize() noexcept;

    /// @brief The scroll position, as the contents (and the scrolling element's scroll APIs) see it.
    KRYS_NODISCARD ScrollPosition ContentsScrollPosition() const noexcept
    {
      return _scrollPosition;
    }

    void SetContentsScrollPosition(
      const ScrollPosition &position,
      const ScrollPositionChangeOptions &options = ScrollPositionChangeOptions::CreateProgrammatic()) noexcept
    {
      SetScrollPosition(position, options);
    }

    /// @brief Scrolls by @p delta, clamped to the scroll range.
    void ScrollBy(const SizeI &delta) noexcept
    {
      SetScrollPosition(GetScrollPosition() + delta);
    }

    /// @brief Scrolls to @p scrollPosition, clamped to the scroll range unless @p options say otherwise.
    void SetScrollPosition(const ScrollPosition &scrollPosition,
                           const ScrollPositionChangeOptions &options =
                             ScrollPositionChangeOptions::CreateProgrammatic()) noexcept;

    void SetScrollOffsetWithOptions(Maybe<int32> x, Maybe<int32> y,
                                    const ScrollPositionChangeOptions &options) noexcept;

    void SetScrollOffsetWithOptions(const ScrollOffset &scrollOffset,
                                    const ScrollPositionChangeOptions &options) noexcept;

    KRYS_NODISCARD ScrollPosition
      AdjustScrollPositionWithinRange(const ScrollPosition &scrollPosition) const noexcept;

    /// @brief The scroll position fixed-position boxes are placed relative to: the scroll position (there's
    /// no visual viewport, page scale, header or rubber-banding).
    KRYS_NODISCARD LayoutPoint ScrollPositionForFixedPosition() const noexcept;

    /// @brief The scroll position fixed position content is laid out against.
    KRYS_NODISCARD LayoutPoint ScrollPositionRespectingCustomFixedPosition() const noexcept
    {
      return ScrollPositionForFixedPosition();
    }

    /// @brief The rect fixed-position boxes are laid out in: the visible content.
    KRYS_NODISCARD LayoutRect RectForFixedPositionLayout() const noexcept;

    /// @brief The size of the layout viewport: the initial containing block's.
    KRYS_NODISCARD LayoutSize BaseLayoutViewportSize() const noexcept;

    /// @brief The layout viewport, in document coordinates: the initial containing block's size at the scroll
    /// position.
    KRYS_NODISCARD LayoutRect LayoutViewportRect() const noexcept;

    /// @brief Scrolls the view so @p absoluteRect (in the contents' coordinates) is visible as asked, unless
    /// it's fixed on both axes.
    void ScrollRectToVisibleInTopLevelView(const LayoutRect &absoluteRect, EnumSet<BoxAxis> isFixed,
                                           const ScrollRectToVisibleOptions &options) noexcept;

    KRYS_NODISCARD bool IsScrollCornerVisible() const noexcept override
    {
      return !ScrollCornerRect().IsEmpty();
    }

    /// @brief The corner between the scrollbars, in the view's coordinates (empty without both, or with
    /// overlay scrollbars).
    KRYS_NODISCARD RectI ScrollCornerRect() const noexcept override;

    KRYS_NODISCARD Scrollbar *HorizontalScrollbar() const noexcept override
    {
      return _horizontalScrollbar.get();
    }

    KRYS_NODISCARD Scrollbar *VerticalScrollbar() const noexcept override
    {
      return _verticalScrollbar.get();
    }

    KRYS_NODISCARD ScrollbarMode HorizontalScrollbarMode() const noexcept override
    {
      return _horizontalScrollbarMode;
    }

    KRYS_NODISCARD ScrollbarMode VerticalScrollbarMode() const noexcept override
    {
      return _verticalScrollbarMode;
    }

    /// @brief Sets when the view shows each scrollbar (and so whether the user can scroll on that axis), and
    /// adds or removes the scrollbars to match.
    void SetScrollbarModes(ScrollbarMode horizontalMode, ScrollbarMode verticalMode,
                           bool horizontalLock = false, bool verticalLock = false) noexcept;

    void SetHorizontalScrollbarMode(ScrollbarMode mode, bool lock = false) noexcept
    {
      SetScrollbarModes(mode, VerticalScrollbarMode(), lock, _verticalScrollbarLock);
    }

    void SetVerticalScrollbarMode(ScrollbarMode mode, bool lock = false) noexcept
    {
      SetScrollbarModes(HorizontalScrollbarMode(), mode, _horizontalScrollbarLock, lock);
    }

    enum class ScrollbarModesCalculationStrategy : bool
    {
      RulesFromWebContentOnly,
      AnyRule,
    };

    /// @brief The scrollbar modes the root's (or the body's) `overflow` asks for.
    void CalculateScrollbarModesForLayout(
      ScrollbarMode &hMode, ScrollbarMode &vMode,
      ScrollbarModesCalculationStrategy strategy = ScrollbarModesCalculationStrategy::AnyRule) const noexcept;

    /// @brief Gets the view ready for a layout of @p layoutRoot: its scrollbar modes, and marking the root
    /// (or the body) for layout if the size content is laid out at changed.
    void WillDoLayout(const RenderElement &layoutRoot) noexcept;

    /// @brief The steps after layout for scroll snapping: finds the view's snap positions, and re-snaps to
    /// them.
    void UpdateSnapOffsetsAndResnap() noexcept;

    /// @brief Has @p area's smooth scroll serviced in the frames to come.
    void AddScrollableAreaForAnimatedScroll(ScrollableArea &area) noexcept;

    /// @brief Moves the smooth scrolls to where they are at @p now.
    void ServiceScrollAnimations(MonotonicTime::duration now) noexcept;

    void RegisterForAnimatedScroll() noexcept override;

    /// @brief Whether the user can scroll the view: it has overflow, and `overflow` doesn't hide both axes.
    KRYS_NODISCARD bool IsScrollable() const noexcept;

    /// @brief Scrolls the view by a step of @p granularity in a direction relative to the document's writing
    /// mode.
    /// @return Whether it scrolled.
    bool LogicalScroll(ScrollLogicalDirection direction, ScrollGranularity granularity,
                       ScrollIsAnimated animated = ScrollIsAnimated::No) noexcept;

    /// @brief Whether the root's writing mode is horizontal (its blocks stack vertically).
    KRYS_NODISCARD bool IsVerticalDocument() const noexcept;

    /// @brief Whether the document's block direction is flipped (`vertical-rl`).
    KRYS_NODISCARD bool IsFlippedDocument() const noexcept;

    KRYS_NODISCARD bool IsScrollableOrRubberbandable() const noexcept override
    {
      return IsScrollable();
    }

    KRYS_NODISCARD bool ScrollAnimatorEnabled() const noexcept override;

    /// @brief The view's scrollbar at @p windowPoint, if any.
    KRYS_NODISCARD Scrollbar *ScrollbarAtPoint(const PointI &windowPoint) const noexcept;

    /// @brief Whether @p windowPoint is in the corner past the end of a scrollbar, where a press does
    /// nothing.
    KRYS_NODISCARD bool IsPointInScrollbarCorner(const PointI &windowPoint) const noexcept;

    /// @brief Whether a scrollbar stops short of the view's edge, leaving a corner.
    KRYS_NODISCARD bool ScrollbarCornerPresent() const noexcept;

    KRYS_NODISCARD ScrollbarWidth ScrollbarWidthStyle() const noexcept override;

    KRYS_NODISCARD Maybe<ScrollbarColor> ScrollbarColorStyle() const noexcept override;

    void ScrollbarAppearanceChanged() noexcept override;

    void ScrollbarStyleChanged() noexcept override;

    /// @brief Whether the viewport's scrollbars are dark: the root's `color-scheme` where it sets one, or
    /// else the document's.
    KRYS_NODISCARD bool UseDarkAppearanceForScrollbars() const noexcept override;

    /// @brief Makes the overlay scrollbars light over a dark document background (or, with none, a dark
    /// appearance), as the root's or the body's style, or the base background colour, changes.
    void RecalculateScrollbarOverlayStyle() noexcept;

    /// @brief Calls @p function with the view and every scroller and list box in it.
    /// @brief Adds @p scrollableArea to the view's scrollable areas.
    /// @return Whether it wasn't there already.
    bool AddScrollableArea(ScrollableArea &scrollableArea) noexcept;

    /// @brief Removes @p scrollableArea from the view's scrollable areas.
    /// @return Whether it was there.
    bool RemoveScrollableArea(ScrollableArea &scrollableArea) noexcept;

    KRYS_NODISCARD bool ContainsScrollableArea(const ScrollableArea &scrollableArea) const noexcept;

    KRYS_NODISCARD const HashSet<ScrollableArea *> &ScrollableAreas() const noexcept
    {
      return _scrollableAreas;
    }

    void ForEachScrollableArea(const Func<void(ScrollableArea &)> &function) noexcept;

    /// @brief Repaints the scrollbars of the view and of every scroller and list box in it, for a change in
    /// the page's dark appearance.
    void InvalidateScrollbarsForAllScrollableAreas() noexcept;

    KRYS_NODISCARD ScrollAnchoringController *GetScrollAnchoringController() const noexcept override
    {
      return _scrollAnchoringController.get();
    }

    /// @brief Adds @p scrollableArea to those whose scroll anchors `ChooseScrollAnchors` chooses.
    void QueueScrollableAreaForAnchorChoice(ScrollableArea &scrollableArea) noexcept;

    /// @brief Chooses the scroll anchors that have been asked for: something may be about to move.
    void ChooseScrollAnchors() noexcept;

    /// @brief Adds (or with Dequeue removes, from those whose anchors are to be chosen too) @p scrollableArea
    /// to those whose scroll anchors are adjusted after the next layout.
    void QueueScrollableAreaForScrollAnchoringUpdate(ScrollableArea &scrollableArea) noexcept;

    void DequeueScrollableAreaForScrollAnchoringUpdate(ScrollableArea &scrollableArea) noexcept;

    /// @brief Chooses the scroll anchors of the view and its scrollers that have none.
    void UpdateScrollAnchoringElementsForScrollableAreas() noexcept;

    /// @brief Adjusts the queued scrollable areas for how far their scroll anchors moved.
    /// @see https://drafts.csswg.org/css-scroll-anchoring/#scroll-adjustment
    void UpdateScrollAnchoringPositionForScrollableAreas() noexcept;

    KRYS_NODISCARD OverscrollBehavior HorizontalOverscrollBehavior() const noexcept override;

    KRYS_NODISCARD OverscrollBehavior VerticalOverscrollBehavior() const noexcept override;

    /// @brief The scrollable area enclosing the view: none, as there are no frames.
    KRYS_NODISCARD ScrollableArea *EnclosingScrollableArea() const noexcept override
    {
      return nullptr;
    }

    KRYS_NODISCARD bool ShouldPlaceVerticalScrollbarOnLeft() const noexcept override;

    /// @brief Fires `scrollend` at the document after a scroll it fired `scroll` for.
    void ScrollDidEnd() noexcept override;

    void UpdateAnchorPositionedAfterScroll() noexcept override;

    /// @brief Called when what the viewport shows may have changed (scrolling, resizing, layout): resumes the
    /// image animations now visible.
    // FIXME: The visible viewport rect, once there's one.
    void ViewportContentsChanged() noexcept;

    void ResumeVisibleImageAnimations(const RectI &visibleRect) noexcept;

    void ResumeVisibleImageAnimations() noexcept;

    /// @brief The animated images in it that stopped as they were out of view.
    KRYS_NODISCARD PausedImages &EnsurePausedImages() noexcept;

    KRYS_NODISCARD PausedImages *ExistingPausedImages() noexcept
    {
      return _pausedImages.get();
    }

    // Conversions between the view's coordinates (its frame's, at the origin, as there's no widget tree) and
    // the contents'.
    KRYS_NODISCARD PointI ViewToContents(const PointI &point) const noexcept;

    KRYS_NODISCARD PointI ContentsToView(const PointI &point) const noexcept;

    KRYS_NODISCARD PointF ViewToContents(const PointF &point) const noexcept;

    KRYS_NODISCARD PointF ContentsToView(const PointF &point) const noexcept;

    KRYS_NODISCARD RectI ViewToContents(RectI rect) const noexcept;

    KRYS_NODISCARD RectI ContentsToView(RectI rect) const noexcept;

#pragma endregion

    // Painting

    /// @brief Paints the view's part of @p rect (in the view's coordinates): its visible contents, scrolled
    /// by the scroll position, its scrollbars and the pan scroll icon.
    void Paint(GraphicsContext &context, const RectI &rect) noexcept;

    /// @brief Paints the view from its document's box layout, which is brought up to date first if it was
    /// dropped. Styles and the render tree's layout must be up to date. @p pieces, if it's given, cuts it.
    void PaintFragments(GraphicsContext &context, float deviceScaleFactor,
                        painting::FragmentPieceRecorder *pieces = nullptr) noexcept;

    /// @brief The same for @p part of it, in the view's coordinates but wherever it is, over nothing.
    void PaintFragments(GraphicsContext &context, float deviceScaleFactor,
                        const painting::PaintedPart &part) noexcept;

    /// @brief Brings the layers that the document's box layout is painted into up to date, with what's
    /// changed painted when the host draws them.
    /// @return The root one, in the view's coordinates, or null if the host has no layers.
    KRYS_NODISCARD GraphicsLayer *UpdateFragmentLayers() noexcept;

    /// @brief The layers of its box layout, or null if none have been made.
    KRYS_NODISCARD FragmentLayers *ExistingFragmentLayers() const noexcept;

    /// @brief How far a layer scrolls what @p scroller has in it, or null if none does.
    KRYS_NODISCARD Maybe<LayoutSize> LayeredScrollOffset(const Node &scroller) const noexcept;

    /// @brief How far the sticky boxes in its box layout are moved, by their nodes.
    KRYS_NODISCARD HashMap<const Node *, LayoutSize> StickyOffsets() const noexcept;

    /// @brief Paints only the scrollbars of @p scroller, for a layer, with its border box at @p borderBox.
    void PaintLayeredScrollbars(GraphicsContext &context, const Node &scroller,
                                const LayoutRect &borderBox) const noexcept;

    /// @brief Shows what's been drawn on @p canvas, if one of those layers shows its pixels.
    /// @return Whether one does, so that nothing's to be painted for it.
    KRYS_NODISCARD bool ShowDrawn(const HTMLCanvasElement &canvas) noexcept;

    /// @brief Where in it @p element 's box paints from the fragments, or null if it may be anywhere.
    KRYS_NODISCARD Maybe<Region> PaintedAreaOf(const Element &element) const noexcept;

    /// @brief What `PaintFragments` paints differently than when this was last asked, once the box layout is
    /// brought up to date.
    KRYS_NODISCARD ChangedArea TakeChangedArea() noexcept;

    /// @brief Where the fragments of its document's box layout are in the view, or null if that isn't in use
    /// (`Settings::UsesBoxLayout`). Styles and the render tree's layout must be up to date.
    KRYS_NODISCARD const painting::FragmentPlacement *Placement() noexcept;

    /// @brief Where the box layout's fragments are as they were last laid out, whatever has changed since, or
    /// null if it isn't in use or hasn't been.
    KRYS_NODISCARD const painting::FragmentPlacement *LastPlacement() noexcept;

    /// @brief Has the box layout take in what's changed, and gives whether it's in use and could: it can't as
    /// styles or layout are updated.
    KRYS_NODISCARD bool UpdateFragmentsIfPossible() noexcept;

    /// @brief Has the box layout, if it's in use, take in the styles there are so far, for the rest to depend
    /// on: what hasn't got one yet isn't laid out.
    void UpdateFragmentsForStyle() noexcept;

    /// @brief Brings the box layout up to date with all that's marked, if it's in use, as part of a layout.
    void LayOutFragments() noexcept;

    /// @brief `Placement`, or for a node whose rendering is skipped but which is being measured
    /// (`MeasureSkippedContent`), where it would be.
    KRYS_NODISCARD const painting::FragmentPlacement *PlacementFor(const Node &node) noexcept;

    /// @brief Until the next layout, has `PlacementFor` lay out what `content-visibility` skips.
    void MeasureSkippedContent() noexcept
    {
      _measuresSkippedContent = true;
    }

    /// @brief The scroll containers of the document's box layout, or null when `Placement` is.
    KRYS_NODISCARD const ScrollTree *ScrollContainers() noexcept;

    /// @brief What scrolls @p element's box, or null if it isn't a scroll container or `Placement` is null.
    // FIXME: List boxes, which their renderers still scroll.
    KRYS_NODISCARD ElementScroller *ScrollerOf(Element &element) noexcept;

    /// @brief Gives the scrollers what a new layout has for them, which may stop them short or snap them.
    void UpdateScrollersAfterLayout() noexcept;

    /// @brief Finds what's at @p location, in the document, among its fragments, and gives whether it found
    /// anything that nothing under it is looked for past; or null if box layout isn't in use.
    KRYS_NODISCARD Maybe<bool> HitTestFragments(const HitTestRequest &request,
                                                const HitTestLocation &location,
                                                HitTestResult &result) noexcept;

    /// @brief Forgets where the fragments are, as something in the view has scrolled.
    void DropPlacement() noexcept;

    /// @brief Drops the document's box layout, as it's going away.
    void DropFragments() noexcept;

    /// @brief Has the document's box layout take the new styles, and laid out again if they ask for it, once
    /// it's needed.
    void OutdateFragmentStyles() noexcept;

    /// @brief Drops the document's box layout, as something in it has changed, but keeps its boxes for the
    /// next one to take what hasn't from.
    // FIXME: Keep the layout of what hasn't changed too.
    void OutdateFragments() noexcept;

  private:
    /// @brief Lays @p document out from its boxes, or has its box layout take its new styles, if it's needed.
    void UpdateFragments(Document &document) noexcept;

    /// @brief Lays out what @p node, of SVG, is in, if that was left out of date as it's out of view.
    void UpdateSVGFragmentsOf(const Node &node, Document &document) noexcept;

  public:
    /// @brief How far (in pixels) the mouse can be from the start of pan scrolling without it scrolling.
    constexpr static int32 NoPanScrollRadius = 15;

    /// @brief Shows the icon marking the start of pan scrolling, centred on @p iconPosition (in the window).
    void AddPanScrollIcon(const PointI &iconPosition) noexcept;

    /// @brief Hides the pan scroll icon, if it's shown.
    void RemovePanScrollIcon() noexcept;

    /// @brief Damages @p rect of the contents (in the contents' coordinates): the host paints it again.
    /// @see `ScrollView::repaintContentRectangle`, which tells the host window
    /// (`HostWindow::invalidateContentsAndRootView`).
    void RepaintContentRectangle(const RectI &rect) noexcept;

    /// @brief Damages @p rect of the view (in the view's coordinates).
    void InvalidateRect(const RectI &rect) noexcept;

    /// @brief Damages the whole view.
    void RepaintEntireView() noexcept;

    /// @brief Whether anything needs painting again.
    KRYS_NODISCARD bool HasDamage() const noexcept
    {
      return !_damage.IsEmpty();
    }

    /// @brief What needs painting again, in the view's coordinates; the view then has no damage.
    /// @note Take the scrolled contents first: the damage is where the contents are once they've moved.
    KRYS_NODISCARD Region TakeDamage() noexcept;

    /// @brief How the painted contents moved since the host last took them: the host moves its pixels in the
    /// rect to match before painting the damage. Null when nothing moved, and always when the page
    /// composites.
    /// @see `HostWindow::scroll`.
    KRYS_NODISCARD Maybe<ScrolledContents> TakeScrolledContents() noexcept;

    /// @brief The renderers (with fixed backgrounds) that make scrolling repaint the whole view rather than
    /// move its painted contents.
    void AddSlowRepaintObject(const RenderElement &renderer) noexcept;

    void RemoveSlowRepaintObject(const RenderElement &renderer) noexcept;

    KRYS_NODISCARD bool HasSlowRepaintObject(const RenderElement &renderer) const noexcept;

    KRYS_NODISCARD bool HasSlowRepaintObjects() const noexcept
    {
      return !_slowRepaintObjects.empty();
    }

    KRYS_NODISCARD const HashSet<const RenderElement *> &SlowRepaintObjects() const noexcept
    {
      return _slowRepaintObjects;
    }

    /// @brief Fixed and sticky position renderers, which stay put or move differently as the view scrolls.
    void AddViewportConstrainedObject(const RenderLayerModelObject &object) noexcept;

    void RemoveViewportConstrainedObject(const RenderLayerModelObject &object) noexcept;

    /// @brief Whether scrolling repaints the whole view rather than moving the painted contents.
    KRYS_NODISCARD bool UseSlowRepaints() const noexcept;

    /// @brief Paints the document's render view over @p dirtyRect, in the contents' coordinates; only the
    /// subtree to paint, if there's one. Overlay scrollbars paint last, over the content.
    void PaintContents(GraphicsContext &, const RectI &dirtyRect) noexcept;

    /// @brief Paints only @p node and its descendants from now on, or everything if it's null.
    void SetSubtreeToPaint(Node *node) noexcept;

    enum SelectionInSnapshot
    {
      IncludeSelection,
      ExcludeSelection,
    };

    enum CoordinateSpaceForSnapshot
    {
      DocumentCoordinates,
      ViewCoordinates,
    };

    /// @brief Paints @p imageRect for a snapshot, with the composited layers flattened into it: of the
    /// contents (in their coordinates), or of the view as it's scrolled.
    void PaintContentsForSnapshot(GraphicsContext &context, const RectI &imageRect,
                                  SelectionInSnapshot shouldPaintSelection,
                                  CoordinateSpaceForSnapshot coordinateSpace) noexcept;

    void SetPaintBehavior(EnumSet<PaintBehavior> behavior) noexcept
    {
      _paintBehavior = behavior;
    }

    KRYS_NODISCARD EnumSet<PaintBehavior> GetPaintBehavior() const noexcept
    {
      return _paintBehavior;
    }

    KRYS_NODISCARD bool IsPainting() const noexcept
    {
      return _isPainting;
    }

    /// @brief Whether the view paints no base background colour, letting the host's show through.
    KRYS_NODISCARD bool IsTransparent() const noexcept
    {
      return _isTransparent;
    }

    void SetTransparent(bool isTransparent) noexcept;

    /// @brief The colour painted under the document where nothing else is (white by default).
    KRYS_NODISCARD Colour BaseBackgroundColor() const noexcept
    {
      return _baseBackgroundColor;
    }

    /// @brief Sets the base background colour (white for an invalid colour), which also decides the overlay
    /// scrollbars' style.
    void SetBaseBackgroundColor(const Colour &backgroundColor) noexcept;

    /// @brief The view's media type (`screen` by default).
    KRYS_NODISCARD const CSSOMStringAtom &MediaType() const noexcept
    {
      return _mediaType;
    }

    /// @brief Sets the view's media type, and re-evaluates the document's style sheets if it changed.
    void SetMediaType(const CSSOMStringAtom &mediaType) noexcept;

    /// @brief Overrides the size the default viewport units are percentages of; a size may give only its
    /// width or height. The Set...Size functions give both, and Clear... goes back to the view's own. The
    /// same goes for the small and large units.
    void SetOverrideSizeForCSSDefaultViewportUnits(OverrideViewportSize size) noexcept;

    KRYS_NODISCARD Maybe<OverrideViewportSize> OverrideSizeForCSSDefaultViewportUnits() const noexcept
    {
      return _defaultViewportSizeOverride;
    }

    void SetSizeForCSSDefaultViewportUnits(SizeF size) noexcept;

    void ClearSizeOverrideForCSSDefaultViewportUnits() noexcept;

    /// @brief The size the default viewport units (`vw`, `vh`...) are percentages of.
    /// @param rootStyle The root element's style, whose `overflow` and `scrollbar-gutter` decide whether a
    /// scrollbar takes its space from the units; the root's renderer's when null.
    KRYS_NODISCARD SizeF
      SizeForCSSDefaultViewportUnits(const css::ComputedStyle *rootStyle = nullptr) const noexcept;

    void SetOverrideSizeForCSSSmallViewportUnits(OverrideViewportSize size) noexcept;

    void SetSizeForCSSSmallViewportUnits(SizeF size) noexcept;

    void ClearSizeOverrideForCSSSmallViewportUnits() noexcept;

    KRYS_NODISCARD SizeF
      SizeForCSSSmallViewportUnits(const css::ComputedStyle *rootStyle = nullptr) const noexcept;

    void SetOverrideSizeForCSSLargeViewportUnits(OverrideViewportSize size) noexcept;

    void SetSizeForCSSLargeViewportUnits(SizeF size) noexcept;

    void ClearSizeOverrideForCSSLargeViewportUnits() noexcept;

    KRYS_NODISCARD SizeF
      SizeForCSSLargeViewportUnits(const css::ComputedStyle *rootStyle = nullptr) const noexcept;

    KRYS_NODISCARD SizeF
      SizeForCSSDynamicViewportUnits(const css::ComputedStyle *rootStyle = nullptr) const noexcept;

    /// @brief Scrolls what @p node is in, and its document's view, so @p absoluteRect is visible as asked.
    /// @param insideFixed Whether scrolling the view leaves it where it is.
    /// @return Whether anything was asked to scroll.
    static bool ScrollRectToVisible(const LayoutRect &absoluteRect, const Node &node, bool insideFixed,
                                    const ScrollRectToVisibleOptions &options) noexcept;

    /// @brief Scrolls the layers that contain @p renderer so @p absoluteRect is visible as asked.
    /// @return Whether anything was asked to scroll.
    static bool ScrollRectToVisible(const LayoutRect &absoluteRect, const RenderObject &renderer,
                                    bool insideFixed, const ScrollRectToVisibleOptions &options) noexcept;

    /// @brief Scrolls the document's focused element into view, on a zero-delay timer.
    void ScheduleScrollToFocusedElement(SelectionRevealMode selectionRevealMode) noexcept;

    /// @brief Brings the render tree's selection up to date at the next rendering update.
    void ScheduleSelectionUpdate() noexcept;

    /// @brief Cancels a scroll to the focused element that hasn't happened yet.
    void CancelScheduledScrolls() noexcept;

    /// @brief Tells the view the user scrolled it: it cancels a pending scroll to the focused element and,
    /// unless a programmatic scroll is under way, stops keeping the fragment or focused element in view (and,
    /// with a @p userScrollType, stops scrolling to the fragment once the style sheets load).
    void DidUserScroll(Maybe<UserScrollType> userScrollType) noexcept;

    /// @brief Scrolls to the fragment of @p url: makes the element it indicates the document's target and
    /// scrolls it into view (the top of the document for `#top` or an empty fragment), and focuses it.
    /// @return Whether there was something to scroll to.
    /// @see https://html.spec.whatwg.org/multipage/browsing-the-web.html#scroll-to-the-fragment-identifier
    bool ScrollToFragment(const net::Url &url) noexcept;

    /// @brief Scrolls to the element the fragment @p fragmentIdentifier indicates.
    /// @return Whether there was something to scroll to.
    bool ScrollToAnchorFragment(DOMStringView fragmentIdentifier) noexcept;

    /// @brief Clears the document's target, and an SVG document's view from its fragment.
    void ResetScrollAnchor() noexcept;

    /// @brief Keeps @p anchorNode in view as layout changes (null stops it), scrolling to it now.
    void MaintainScrollPositionAtAnchor(ContainerNode *anchorNode) noexcept;

    /// @brief The node the view keeps in view, if any.
    KRYS_NODISCARD ContainerNode *MaintainedScrollPositionAnchor() const noexcept
    {
      return _maintainScrollPositionAnchor.get();
    }

    /// @brief Scrolls to the maintained anchor in a task, as layout may have moved it.
    void ScheduleScrollToAnchor() noexcept;

    /// @brief @p value, in layout units, in CSS pixels: less the page zoom.
    KRYS_NODISCARD int32 MapFromLayoutToCSSUnits(LayoutUnit value) const noexcept;

    /// @brief @p value, in CSS pixels, in layout units: with the page zoom.
    KRYS_NODISCARD LayoutUnit MapFromCSSToLayoutUnits(int32 value) const noexcept;

    /// @brief The viewport's size, with its scrollbars, as `resize` reports changes to it.
    KRYS_NODISCARD SizeI SizeForResizeEvent() const noexcept;

    /// @brief After a layout: has the next rendering update fire `resize` at the window if the viewport's
    /// size or zoom changed since the last time.
    void ScheduleResizeEventIfNeeded() noexcept;

    /// @brief The viewport moved or resized: the window's visual viewport takes its new geometry.
    void LayoutOrVisualViewportChanged() noexcept;

    /// @brief Scrolls to the maintained anchor if a scroll to it is scheduled.
    void ScrollToAnchorNowIfNeeded() noexcept;

    /// @brief The scale from document coordinates to absolute ones: @p usedZoom (which already includes the
    /// page zoom) if given, or else the page zoom.
    KRYS_NODISCARD float DocumentToAbsoluteScaleFactor(Maybe<float> usedZoom = null) const noexcept;

    /// @brief The inverse of DocumentToAbsoluteScaleFactor, and the conversions with it.
    KRYS_NODISCARD float AbsoluteToDocumentScaleFactor(Maybe<float> usedZoom = null) const noexcept;

    KRYS_NODISCARD RectF AbsoluteToDocumentRect(RectF rect, Maybe<float> usedZoom = null) const noexcept;

    /// @brief The offset from document coordinates to client (viewport) ones.
    KRYS_NODISCARD SizeF DocumentToClientOffset() const noexcept;

    KRYS_NODISCARD PointD AbsoluteToDocumentPoint(PointD point, Maybe<float> usedZoom = null) const noexcept;

    KRYS_NODISCARD PointD DocumentToClientPoint(PointD point) const noexcept;

    /// @brief Converts a point in the view's coordinates to the contents' (absolute) coordinates.
    KRYS_NODISCARD PointD WindowToContents(const PointD &point) const noexcept;

    KRYS_NODISCARD PointI WindowToContents(const PointI &point) const noexcept;

    KRYS_NODISCARD PointI ContentsToWindow(const PointI &point) const noexcept;

    KRYS_NODISCARD RectI ContentsToWindow(const RectI &rect) const noexcept;

    /// @brief Where @p rect, in the contents' (absolute) coordinates, is on the screen, as the Krystal.Web
    /// client maps it; empty without a page.
    KRYS_NODISCARD RectI ContentsToScreen(const RectI &rect) const noexcept;

    /// @brief Where @p point, on the screen, is in the contents' (absolute) coordinates; the origin without a
    /// page.
    KRYS_NODISCARD PointI ScreenToContents(const PointI &point) const noexcept;

    KRYS_NODISCARD RectF DocumentToClientRect(RectF rect) const noexcept;

    KRYS_NODISCARD RectF AbsoluteToClientRect(RectF rect, Maybe<float> usedZoom = null) const noexcept;

    /// @brief Converts an absolute rect to one relative to the layout viewport.
    KRYS_NODISCARD RectF AbsoluteToLayoutViewportRect(RectF rect) const noexcept;

    void AvailableContentSizeChanged(AvailableSizeChangeReason reason) noexcept override;

    /// @brief Sets the scrollbars' line and page steps from what's in view, less the root's scroll padding.
    void UpdateScrollbarSteps() noexcept;

  private:
    bool SetHasHorizontalScrollbar(bool hasBar, bool *contentSizeAffected = nullptr) noexcept;

    bool SetHasVerticalScrollbar(bool hasBar, bool *contentSizeAffected = nullptr) noexcept;

    bool SetHasScrollbarInternal(RefPtr<Scrollbar> &scrollbar, ScrollbarOrientation orientation, bool hasBar,
                                 bool *contentSizeAffected) noexcept;

    KRYS_NODISCARD Ref<Scrollbar> CreateScrollbar(ScrollbarOrientation orientation) noexcept;

    /// @brief Lays the view out again if adding or removing a scrollbar changed the size content is laid out
    /// at.
    void UpdateContentsSize() noexcept;

    void ApplyOverflowToViewport(const RenderElement &renderer, ScrollbarMode &hMode,
                                 ScrollbarMode &vMode) const noexcept;

    void AdjustScrollbarsForLayout(bool isFirstLayout) noexcept;

    void MarkRootOrBodyRendererDirty() const noexcept;

    void PaintScrollbars(GraphicsContext &context, const RectI &rect) noexcept;

    /// @brief Fills the scrollbars' area and the scroll corner with the root's background colour, over the
    /// base background colour, so the page's background runs on under the scrollbars, which have no track.
    void PaintScrollbarsBackground(GraphicsContext &context) noexcept;

    KRYS_NODISCARD RectI VisibleContentRectInternal(
      VisibleContentRectIncludesScrollbars scrollbarInclusion) const noexcept override;

    void SetScrollOffset(const ScrollOffset &offset) noexcept override;

    /// @brief Moves the scroll position to @p newPosition, then updates what follows it (the layers, the
    /// scroll events).
    void ScrollTo(const ScrollPosition &newPosition) noexcept;

    void ScrollPositionChanged(const ScrollPosition &oldPosition, const ScrollPosition &newPosition) noexcept;

    /// @brief Moves the painted contents by @p scrollDelta (the change in the scroll position), or repaints
    /// them.
    void ScrollContents(const SizeI &scrollDelta) noexcept;

    /// @brief Moves the painted contents of @p rectToScroll by @p scrollDelta (the contents' move, the
    /// opposite of the scroll position's), repainting the viewport-constrained objects; false when they can't
    /// be moved.
    bool ScrollContentsFastPath(const SizeI &scrollDelta, const RectI &rectToScroll) noexcept;

    void ScrollContentsSlowPath(const RectI &updateRect) noexcept;

    void RepaintSlowRepaintObjects() noexcept;

    /// @brief The host window's half of the fast path: the contents of @p rectToScroll move by @p
    /// scrollDelta, with the damage, and what comes into view is damaged. Nothing, when the page composites.
    void ScrollHostContents(const SizeI &scrollDelta, const RectI &rectToScroll) noexcept;

    /// @brief The part of the view whose painted contents move when it scrolls: the visible contents, without
    /// the scrollbars.
    KRYS_NODISCARD RectI RectToCopyOnScroll() const noexcept;

    /// @brief Scrolls to @p desiredPosition, within the scroll range.
    void UpdateScrollbars(const ScrollPosition &desiredPosition) noexcept;

  public:
    /// @brief Keeps the scrollbars as they are and unpainted (@p suppressed), as while a document loads, so
    /// they don't come and go as its content arrives; or lets them change again, repainting them if
    /// @p repaintOnUnsuppress.
    void SetScrollbarsSuppressed(bool suppressed, bool repaintOnUnsuppress = false) noexcept;

    /// @brief Whether the scrollbars are hidden and left alone, as for the first layout and while the view is
    /// cleared for a new document.
    KRYS_NODISCARD bool ScrollbarsSuppressed() const noexcept
    {
      return _scrollbarsSuppressed;
    }

    /// @brief Lets the scrollbars change again, once the document has been parsed.
    void RestoreScrollbar() noexcept;

    /// @brief Readies the view for a new document: its next layout is a first layout, and its scrollbars
    /// are suppressed until the document is parsed.
    void Clear() noexcept;

  private:
    void ScheduleScrollEvent() noexcept;

    KRYS_NODISCARD LayoutRect GetPossiblyFixedRectToExpose(const LayoutRect &visibleRect,
                                                           const LayoutRect &exposeRect,
                                                           EnumSet<BoxAxis> isFixed,
                                                           const ScrollAlignment &alignX,
                                                           const ScrollAlignment &alignY) const noexcept;

    KRYS_NODISCARD LayoutRect GetPossiblyFixedRectToExpose(const LayoutRect &visibleRect,
                                                           const LayoutRect &exposeRect, bool isFixed,
                                                           const ScrollAlignment &alignX,
                                                           const ScrollAlignment &alignY) const noexcept;

    KRYS_NODISCARD SizeF CalculateSizeForCSSViewportUnitsOverride(
      Maybe<OverrideViewportSize> override, const css::ComputedStyle *rootStyle) const noexcept;

    /// @brief The space the viewport units lose to scrollbars: a non-overlay scrollbar's thickness in each
    /// axis the root (@p rootStyle, or its renderer's) always shows one, or reserves a gutter for.
    /// @see https://drafts.csswg.org/css-values-4/#viewport-relative-lengths
    KRYS_NODISCARD SizeF
      ScrollbarSpaceForCSSViewportUnits(const css::ComputedStyle *rootStyle) const noexcept;

  private:
    constexpr static int32 PanScrollIconSize = 16;

    void InvalidatePanScrollIcon(const PointI &iconPosition) noexcept;

    void ScrollToFocusedElementTimerFired() noexcept;

    void ScrollToFocusedElementInternal() noexcept;

    /// @brief Scrolls the maintained anchor into view: to its top and closest side.
    void ScrollToAnchor() noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::FrameView)
  KRYS_NODISCARD static bool IsType(const krys::web::ScrollableArea &area) noexcept
  {
    return area.IsScrollView();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
