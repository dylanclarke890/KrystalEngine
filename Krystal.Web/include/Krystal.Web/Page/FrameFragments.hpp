#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Animation/Timing/WebAnimationTime.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/DOM/Ranges/SimpleRange.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Page/LayoutChanges.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/Placement/CaretPlacement.hpp"

namespace krys::web::painting
{
  class FragmentPlacement;
}

namespace krys::web::layout
{
  struct UpdatedBlocks;
}

namespace krys::web
{
  class ChangedArea;
  class Document;
  class Element;
  class FrameView;
  class GraphicsContext;
  class Highlight;
  class HitTestLocation;
  class HitTestRequest;
  class HitTestResult;
  class ScrollTree;

  /// @brief A document's box tree, and the fragments it's laid out into.
  class FrameFragments
  {
    KRYS_NON_COPY_MOVABLE(FrameFragments);

  private:
    layout::BoxTree _tree;
    layout::BoxFragment _root;
    /// @brief Where the fragments are, if nothing has scrolled since.
    UniquePtr<painting::FragmentPlacement> _placement;

    /// @brief When that was made, which it's only right for if layers move what's in it.
    Maybe<Seconds> _placedAt;
    UniquePtr<ScrollTree> _scrollTree;

    /// @brief The last ones, which are out of date, for their memory.
    UniquePtr<painting::FragmentPlacement> _sparePlacement;
    UniquePtr<ScrollTree> _spareScrollTree;
    LayoutSize _viewportSize;
    float _pageScale {1};

    /// @brief The size that the root `<svg>` of an SVG image is shown at.
    SizeI _imageSize;

    /// @brief What painting goes by besides the fragments.
    struct ShownHighlight
    {
      dom::SimpleRange Range;
      const Highlight *Of {nullptr};
      int32 Priority {0};
      /// @brief How many were registered before it.
      size_t Order {0};

      friend bool operator==(const ShownHighlight &one, const ShownHighlight &other) noexcept
      {
        return one.Range.Start.Container.get() == other.Range.Start.Container.get()
               && one.Range.Start.Offset == other.Range.Start.Offset
               && one.Range.End.Container.get() == other.Range.End.Container.get()
               && one.Range.End.Offset == other.Range.End.Offset && one.Of == other.Of
               && one.Priority == other.Priority && one.Order == other.Order;
      }
    };

    struct ShownState
    {
      painting::FragmentScrollStates ScrollStates;
      List<painting::FragmentCaret> Carets;
      /// @brief Where those are in the view.
      List<RectI> CaretAreas;
      Maybe<Pair<Position, Position>> Selection;
      /// @brief Where its highlight is in the view, which shows whether the view has the focus.
      RectI SelectionArea;
      bool IsSelectionActive {false};
      ScrollPosition ViewScroll;
      /// @brief The ranges that are highlighted.
      List<ShownHighlight> Highlights;

      friend bool operator==(const ShownState &, const ShownState &) noexcept = default;
    };

    /// @brief How that was when it was last asked for.
    Maybe<ShownState> _shownState;
    /// @brief How far the view was scrolled when areas of it that changed were last noted.
    ScrollPosition _areaScroll;
    /// @brief The boxes that may have something to scroll, as of when they were last looked for.
    List<const layout::Box *> _scrollers;
    /// @brief Which of those layers can scroll, as of when that was last found.
    painting::LayeredScrollers _foundScrollers;
    /// @brief The layers of its stacking contexts, as far as nothing about them has changed since.
    painting::KnownStackingContexts _knownContexts;
    /// @brief Whether the scrollers are of what's laid out now.
    bool _hasScrollers {false};
    /// @brief Whether nothing about the boxes has changed since that was found.
    bool _hasFoundScrollers {false};
    /// @brief The boxes that may be scrolled, if they've been asked for since what's laid out last changed.
    mutable Maybe<List<const layout::Box *>> _scrolledBoxes;
    /// @brief The scroll containers whose content layers scroll since it was last painted.
    HashMap<const layout::Box *, const layout::BoxFragment *> _layeredScrollers;
    /// @brief The outermost `<svg>`s out of view whose content has changed, and hasn't been laid out since.
    List<WeakPtr<Element>> _outdatedSVGs;

  public:
    /// @brief Builds the boxes of @p document, whose styles must be up to date, and lays them out in a
    /// viewport of @p viewportSize, with what `content-visibility` skips too if @p laysOutSkippedContent.
    /// Boxes that nothing has changed are taken from @p previous, the document's last, if it's given.
    FrameFragments(Document &document, LayoutSize viewportSize, UniquePtr<layout::BoxTree> previous = nullptr,
                   bool laysOutSkippedContent = false) noexcept;

    ~FrameFragments() noexcept;

    /// @brief Whether they were laid out in a viewport of @p viewportSize at the page scale @p pageScale, and
    /// if they're an SVG image's, at the size that it's shown at.
    KRYS_NODISCARD bool IsFor(LayoutSize viewportSize, float pageScale) const noexcept;

    /// @brief What of the page can be scrolled to, from the view's top left when it isn't scrolled.
    /// @see https://drafts.csswg.org/cssom-view/#scrolling-area
    KRYS_NODISCARD RectI DocumentRect() const noexcept;

    KRYS_NODISCARD bool HasVerticalScrollbar() const noexcept
    {
      return _root.HasVerticalScrollbar;
    }

    KRYS_NODISCARD bool HasHorizontalScrollbar() const noexcept
    {
      return _root.HasHorizontalScrollbar;
    }

    /// @brief Lays the same boxes out again in a viewport of @p viewportSize, once Update has dealt with all
    /// that's marked.
    /// @return Whether that's done: if not, the boxes have to be made again.
    KRYS_NODISCARD bool LayOutIn(LayoutSize viewportSize, const Document &document,
                                 ChangedArea &changedArea) noexcept;

    /// @brief What was laid out and shown, before all of it is laid out again.
    struct Last
    {
      LayoutPlaces Places;
      Maybe<ShownState> Shown;
      Maybe<painting::FragmentScrollState> PageScroll;
      List<Pair<const Element *, painting::FragmentScrollState>> Scrolls;
      ScrollPosition AreaScroll;
      LayoutRect Overflow;
      RectEdges<LayoutUnit> ScrollbarSpace;
    };

    /// @brief Takes that, for the ones that are laid out next, while @p TakeBoxes hasn't been called.
    KRYS_NODISCARD Last TakeLast() noexcept;

    /// @brief Adds what @p view paints otherwise to @p changedArea, now that these are in place of @p last.
    /// Nodes are still marked with what had it laid out.
    void AddChangesSince(Last last, const FrameView &view, ChangedArea &changedArea) noexcept;

    /// @brief Updates what's marked in @p document where it is: what's in `<svg>`s, blocks that only move
    /// what comes after them, and then what only needs its new style.
    /// @return Whether it could; if not, they're to be laid out again, from the boxes there are.
    /// @param changedArea Given what's painted differently.
    KRYS_NODISCARD bool Update(Document &document, ChangedArea &changedArea) noexcept;

    /// @brief Lays out what's in the `<svg>`s that were left as they were out of view, if they're close to it
    /// by now, or @p asked, which something asks about, is in one.
    /// @return Whether it could; if not, all of it is to be laid out again.
    KRYS_NODISCARD bool UpdateOutdatedSVGs(const Document &document, ChangedArea &changedArea,
                                           const Node *asked = nullptr) noexcept;

    /// @brief Gives @p changedArea what's painted differently in @p view for something else than what's in
    /// the document since this was last asked: scrolling, the carets, the selection or highlights.
    void AddChangedState(const FrameView &view, ChangedArea &changedArea) noexcept;

    /// @brief The boxes, for the next ones to take what hasn't changed from. The fragments go, and nothing
    /// else may be asked of them.
    KRYS_NODISCARD UniquePtr<layout::BoxTree> TakeBoxes() noexcept;

    /// @brief Where they are in @p view, scrolled as far as it and its scroll containers are.
    KRYS_NODISCARD const painting::FragmentPlacement &PlacementIn(const FrameView &view) noexcept;

    /// @brief Their scroll containers.
    KRYS_NODISCARD const ScrollTree &ScrollContainersIn(const FrameView &view) noexcept;

    /// @brief Forgets where they are, as something has scrolled.
    void DropPlacement() noexcept;

    /// @brief Finds what's at @p location, in the document, for @p request.
    /// @return Whether it found anything that nothing under it is looked for past.
    bool HitTest(const HitTestRequest &request, const HitTestLocation &location, HitTestResult &result,
                 const FrameView &view) noexcept;

    /// @brief How far what @p scroller has in it is scrolled in @p view, or null if no layer does that.
    KRYS_NODISCARD Maybe<LayoutSize> LayeredScrollOffset(const Node &scroller,
                                                         const FrameView &view) const noexcept;

    /// @brief How far the sticky boxes are moved in @p view, by their nodes.
    KRYS_NODISCARD HashMap<const Node *, LayoutSize> StickyOffsetsIn(const FrameView &view) const noexcept;

    /// @brief Paints only the scrollbars of @p scroller, whose content a layer scrolls, with its border box
    /// at
    /// @p borderBox.
    void PaintLayeredScrollbars(GraphicsContext &context, const Node &scroller, const LayoutRect &borderBox,
                                const FrameView &view) const noexcept;

    /// @brief Where in @p view @p element 's box paints, or null if it may be anywhere.
    KRYS_NODISCARD Maybe<Region> PaintedAreaOf(const Element &element, const FrameView &view) noexcept;

    /// @brief Paints what @p view shows of them: the document scrolled as far as the view is, over the view's
    /// base background, with its scrollbars.
    void Paint(GraphicsContext &context, const FrameView &view, float deviceScaleFactor = 1,
               painting::FragmentPieceRecorder *pieces = nullptr) noexcept;

    /// @brief Paints @p part of them where @p view has them, past its edges too, over nothing.
    void PaintPart(GraphicsContext &context, const FrameView &view, float deviceScaleFactor,
                   const painting::PaintedPart &part) noexcept;

  private:
    /// @brief Forgets what scrolls, as that may be something else now.
    void DropScrollTree() noexcept;

    /// @brief Makes and lays out what's in the outermost @p svgs again, and takes their marks off.
    /// @return Whether it could.
    KRYS_NODISCARD bool UpdateSVGs(Span<Element *const> svgs, const Document &document,
                                   ChangedArea &changedArea) noexcept;

    /// @brief Whether the content of @p svg, an outermost one with changes in it, can be left as it is until
    /// it's close to being in @p view: it shows nothing outside its box, and nothing else uses what's in it.
    KRYS_NODISCARD bool CanLeaveOutdated(Element &svg, const FrameView &view) noexcept;

    /// @brief Whether the box of @p svg is in @p view, or about half of that away from it.
    KRYS_NODISCARD bool IsCloseToView(const Element &svg, const FrameView &view) noexcept;

    /// @brief What an update in place has changed in what's shown.
    struct InPlaceArea
    {
      /// @brief Where, in the view, or null if that's not known.
      Maybe<RectI> InView;

      /// @brief The nodes whose layers that's in, or null for what's in none.
      SmallList<Node *, 2> Around;

      /// @brief Those whose own layers have moved, or have something else in them.
      SmallList<Node *, 4> Layers;

      /// @brief Whether the block is of another height, so that what comes after it moves.
      bool HasGrown {false};
    };

    /// @brief Where @p area, in the root's fragment, is in @p view, with what highlights reach past it.
    KRYS_NODISCARD RectI InViewOf(LayoutRect area, const FrameView &view) const noexcept;

    /// @brief Lays out each of @p marked again where it is, with the block that it's in, which must only move
    /// what comes after it.
    /// @return Whether all of them could be; if not, those before the first that couldn't are.
    KRYS_NODISCARD bool UpdateInPlace(Span<Node *const> marked, const Document &document,
                                      ChangedArea &changedArea) noexcept;

    /// @brief Does so with @p marked alone, but for what's around its block, and takes that one's marks off.
    KRYS_NODISCARD bool UpdateInPlace(Node &marked, const Document &document, List<InPlaceArea> &areas,
                                      layout::UpdatedBlocks &blocks) noexcept;

    /// @brief Gives what's still marked in @p document its new style, if none of it needs laying out.
    /// @return Whether it could; if not, it's all as it was.
    KRYS_NODISCARD bool Restyle(Document &document, ChangedArea &changedArea) noexcept;

    /// @brief How far each scroll container was scrolled when that was last asked for, by its element: its
    /// box may be replaced.
    KRYS_NODISCARD List<Pair<const Element *, painting::FragmentScrollState>> ShownScrolls() const noexcept;

    /// @brief Notes @p scrolls, from before boxes were replaced, for the boxes there are now.
    void SetShownScrolls(const List<Pair<const Element *, painting::FragmentScrollState>> &scrolls) noexcept;

    /// @brief That scroller's fragment.
    KRYS_NODISCARD const layout::BoxFragment *LayeredScroller(const Node &scroller) const noexcept;

    /// @brief Whether scrolling @p view moves all of the page, but for the view's scrollbars.
    KRYS_NODISCARD bool ScrollsTogether(const FrameView &view) const noexcept;

    /// @brief Whether @p changedArea takes areas of @p view as it's scrolled now, rather than being all of
    /// it: what's in it is moved with the page if that's been scrolled since.
    KRYS_NODISCARD bool TakesAreas(const FrameView &view, ChangedArea &changedArea) noexcept;

    /// @brief Does that for how far @p view is scrolled alone.
    KRYS_NODISCARD bool MoveAreas(const FrameView &view, ChangedArea &changedArea) noexcept;

    /// @brief Gives @p changedArea what @p element's boxes in @p view paint, or all of the view if what's in
    /// them, or around them, may paint more differently.
    /// If @p isOnlyItself, what's in them that has layers is as it was, whatever they paint.
    void AddFragmentsOf(const Element &element, const FrameView &view, ChangedArea &changedArea,
                        bool isOnlyItself = false) noexcept;

    /// @brief Gives @p changedArea where @p box, a scroll container's in @p view that has scrolled, is.
    void AddScrolled(const layout::Box &box, const FrameView &view, ChangedArea &changedArea) noexcept;

    KRYS_NODISCARD static List<ShownHighlight> HighlightsIn(const Document &document) noexcept;

    /// @brief Adds where the scrollbars of @p view are.
    static void AddScrollbarsOf(const FrameView &view, ChangedArea &changedArea) noexcept;

    /// @brief Adds where @p placed paints, as AddFragmentsOf.
    void AddPlaced(const painting::PlacedFragment &placed, const painting::FragmentPlacement &placement,
                   ChangedArea &changedArea, bool isOnlyItself) noexcept;

    /// @brief Adds what's in @p fragment that's in layers, or painted as one.
    void AddLayersOf(const layout::BoxFragment &fragment, const painting::FragmentPlacement &placement,
                     ChangedArea &changedArea) noexcept;

    /// @brief Adds all that shows in @p box, a scroll container, whatever layers it's in.
    void AddContentOf(const layout::Box &box, const FrameView &view, ChangedArea &changedArea) noexcept;

    /// @brief The selection's and a drag's carets that show in @p view, and where they are there.
    KRYS_NODISCARD List<Pair<painting::PlacedCaret, Colour>> PlacedCaretsIn(const FrameView &view) noexcept;

    /// @brief The selection's and a drag's carets that show in @p view.
    KRYS_NODISCARD painting::FragmentCarets CaretsIn(const FrameView &view) noexcept;

    /// @brief How far @p view and the scroll containers in it are scrolled.
    KRYS_NODISCARD painting::FragmentScrollStates ScrollStatesIn(const FrameView &view) const noexcept;

    /// @brief How far @p view is scrolled in the document's own pixels, down to a whole one if it's scaled.
    KRYS_NODISCARD ScrollPosition DocumentScrollIn(const FrameView &view) const noexcept;

    /// @brief What takes the document, scrolled so far, to @p view: its page scale.
    KRYS_NODISCARD AffineTransform ToView(const FrameView &view) const noexcept;
  };
}
