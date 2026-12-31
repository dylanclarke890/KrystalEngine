#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"

namespace krys::web
{
  class Node;
  class Text;
}

namespace krys::web::layout
{
  class BoxTree;
  struct SVGFragment;
}

namespace krys::web::painting
{
  /// @brief @p root, an initial containing block's fragment in @p tree, with the boxes that
  /// scrolling moves, sticky ones and those that follow their anchors, where it has moved them to, or null if
  /// it has none. @p viewport is where the viewport is, if not where it is.
  KRYS_NODISCARD Maybe<layout::BoxFragment>
    WithStuckFragments(const layout::BoxTree &tree, const layout::BoxFragment &root,
                       const FragmentScrollStates &scrollStates,
                       const Maybe<LayoutRect> &viewport = null) noexcept;

  /// @brief How far scrolling moves the boxes it does in @p root, an initial containing block's fragment, or
  /// null if some are inline, which take WithStuckFragments.
  KRYS_NODISCARD Maybe<layout::StickyOffsets>
    StickyOffsetsIn(const layout::BoxTree &tree, const layout::BoxFragment &root,
                    const FragmentScrollStates &scrollStates) noexcept;

  /// @brief What takes the space of @p fragment, from its border box's top left, to the one its border box is
  /// @p borderBox in: its transform, along @p motionPath if that depends on its containing block, and the
  /// perspective of @p parent, whose border box is @p parentBorderBox. It's null if it has neither.
  /// @see https://drafts.csswg.org/css-transforms-2/#transform-rendering
  KRYS_NODISCARD Maybe<TransformationMatrix> FragmentTransformOf(const layout::BoxFragment &fragment,
                                                                 const LayoutRect &borderBox,
                                                                 const layout::Box *parent,
                                                                 const LayoutRect &parentBorderBox,
                                                                 const MotionPathData *motionPath) noexcept;

  /// @brief Where a fragment is in the page: a box's, an inline box's or text's on a line, a table column's
  /// or an SVG element's.
  struct PlacedFragment
  {
    /// @brief The box's fragment, or that of the block container, table or outermost `<svg>` it's in.
    const layout::BoxFragment *Fragment {nullptr};

    /// @brief The fragment that a box's own is in.
    const layout::BoxFragment *Parent {nullptr};

    /// @brief What's on a line, if it's that.
    const layout::InlineFragment *Item {nullptr};

    /// @brief The table's column or column group, if it's that.
    const layout::TableColumnFragment *Column {nullptr};

    /// @brief The SVG element's, if it's that.
    const layout::SVGFragment *SVG {nullptr};

    /// @brief Its border box in its space, or for an SVG element, its object bounding box.
    RectF Rect;

    /// @brief Where its border box is in its document, or in the `<foreignObject>` it's in, if nothing's
    /// scrolled or transformed.
    LayoutPoint LayoutLocation;

    /// @brief How far `position: sticky`, its own and that of what it's in, has moved it from where it's laid
    /// out, which @p LayoutLocation and @p Rect include.
    LayoutSize StickyOffset;

    /// @brief Whether it's an inline box's on a line of its own for a block in it.
    bool HoldsBlock {false};

    /// @brief The space it's in, which `FragmentPlacement` knows.
    size_t Space {0};

    /// @brief The innermost of what clips it, which `FragmentPlacement` knows, if anything does.
    Maybe<size_t> Clip {};

    /// @brief Whether it's a block-level or atomic inline-level box's own.
    KRYS_NODISCARD bool IsBox() const noexcept
    {
      return !Item && !Column && !SVG;
    }

    /// @brief The box it's a fragment of.
    KRYS_NODISCARD const layout::Box &GeneratingBox() const noexcept;

    /// @brief Whether it's only there for what goes on past its box's end in another column.
    KRYS_NODISCARD bool IsPastBoxEnd() const noexcept;
  };

  /// @brief A run of a text node's characters on a line: what a text fragment shows, or a line break kept in
  /// the text.
  struct PlacedTextRun
  {
    /// @brief The characters, by offsets into the node's text.
    uint32 Start {0};
    uint32 End {0};
    bool IsLineBreak {false};

    const layout::BoxFragment *Container {nullptr};

    /// @brief The line of @p Container it's on.
    const layout::LineFragment *Line {nullptr};

    /// @brief Its fragment, or for SVG text, its element's.
    const PlacedFragment *Placed {nullptr};
  };

  /// @brief A box's overflow clip or `clip`, and where it is.
  struct PlacedClip
  {
    FragmentOverflowClip Clip;

    /// @brief The space it's in.
    size_t Space {0};

    /// @brief The next one out that clips what this does.
    Maybe<size_t> Parent {};
  };

  class FragmentPlacement;

  /// @brief The part of @p item, a text fragment at @p rect, from @p start to @p end in what it shows.
  KRYS_NODISCARD RectF FragmentTextPartRect(const layout::InlineFragment &item, RectF rect, uint32 start,
                                            uint32 end) noexcept;

  /// @brief Where fragments are in the view @p node is shown in, or null if its box layout isn't in use or is
  /// out of date.
  KRYS_NODISCARD const FragmentPlacement *PlacementOf(const Node &node) noexcept;

  /// @brief Where each fragment of a fragment tree is in the view: scrolled, stuck and transformed. Those of
  /// a node are placed as they're asked for, by way of only what they're in, until that has taken about as
  /// long as placing all of them, which is done then.
  class FragmentPlacement
  {
    KRYS_NON_COPY_MOVABLE(FragmentPlacement);

  private:
    const layout::BoxTree &_tree;
    const layout::BoxFragment *_root;
    FragmentScrollStates _scrollStates;
    /// @brief The fragment trees with stuck boxes moved, which the placed fragments are of in place of
    /// those laid out.
    List<UniquePtr<layout::BoxFragment>> _stuck;

    mutable bool _isForNow {false};

    /// @brief How far the sticky boxes are moved, unless there are copies of them that are.
    Maybe<layout::StickyOffsets> _stickyOffsets;
    /// @brief What takes each space to the view.
    List<TransformationMatrix> _spaces;
    List<PlacedClip> _clips;

    /// @brief The fragments of the nodes that have been asked for, of which most have one. They're referred
    /// to while others are added.
    /// @brief What a node's fragments are, if they were placed in this round: from another, only the memory
    /// is of use.
    struct PlacedNode
    {
      uint64 Round {0};
      SmallList<PlacedFragment, 1> Fragments;
    };

    NodeHashMap<const Node *, PlacedNode> _placed;
    uint64 _round {0};
    mutable HashMap<const Text *, List<PlacedTextRun>> _textRuns;

  public:
    /// @brief Places the fragments under @p root, laid out from @p tree, which both outlive this. @p toView
    /// takes the scrolled document to the view, if the page is scaled.
    FragmentPlacement(const layout::BoxTree &tree, const layout::BoxFragment &root,
                      FragmentScrollStates scrollStates, const AffineTransform &toView = {}) noexcept;

    ~FragmentPlacement() noexcept;

    /// @brief Forgets all that it refers to, but keeps the memory for PlaceAgain. Nothing else may be asked
    /// of it until then.
    void Forget() noexcept;

    /// @brief Makes it that of @p root, in the same tree, instead.
    void PlaceAgain(const layout::BoxFragment &root, FragmentScrollStates scrollStates,
                    const AffineTransform &toView = {}) noexcept;

    /// @brief How far its sticky boxes are moved, or null if some are inline and have been moved in a copy.
    KRYS_NODISCARD const Maybe<layout::StickyOffsets> &KnownStickyOffsets() const noexcept
    {
      return _stickyOffsets;
    }

    /// @brief The root of the fragment tree, with its stuck boxes moved if they had to be copied for it.
    KRYS_NODISCARD const layout::BoxFragment &Root() const noexcept
    {
      return *_root;
    }

    /// @brief Whether some are where their layers have moved them to, which is only so for now.
    KRYS_NODISCARD bool IsForNow() const noexcept
    {
      return _isForNow;
    }

    /// @brief Whether some fragments are copies, moved to where they've stuck.
    KRYS_NODISCARD bool HasStuckFragments() const noexcept
    {
      return !_stuck.empty();
    }

    KRYS_NODISCARD const layout::BoxTree &Tree() const noexcept
    {
      return _tree;
    }

    /// @brief The fragments of the box @p node generates, in the order they're laid out, or none if it
    /// generates no box.
    KRYS_NODISCARD Span<const PlacedFragment> FragmentsOf(const Node &node) const noexcept;

    /// @brief The fragments of @p box, or none if a node doesn't generate it.
    KRYS_NODISCARD Span<const PlacedFragment> FragmentsOf(const layout::Box &box) const noexcept;

    /// @brief How far what's in @p box is scrolled.
    KRYS_NODISCARD LayoutSize ScrollOffsetOf(const layout::Box &box) const noexcept;

    /// @brief The runs of @p text that show, or keep a line, in the order of its characters.
    KRYS_NODISCARD Span<const PlacedTextRun> TextRunsOf(const Text &text) const noexcept;

    /// @brief Takes @p rect, in the space @p placed is in, to the view.
    KRYS_NODISCARD QuadF ToView(const PlacedFragment &placed, const RectF &rect) const noexcept;

    /// @brief Takes @p point, in the view, to the space @p placed is in, or gives null if that's seen
    /// edge-on.
    KRYS_NODISCARD Maybe<PointF> FromView(const PlacedFragment &placed, PointF point) const noexcept;

    /// @brief What's left of @p rect, in the space @p placed is in, of what clips @p placed: in the view, or
    /// in the space of @p container, a box around it, of what clips it in there. It's null if that's
    /// nothing, though a rectangle that only touches a clip's edge is left. @p clipRect gives what a clip
    /// leaves.
    KRYS_NODISCARD Maybe<RectF>
      ClippedRectOf(const PlacedFragment &placed, RectF rect, const PlacedFragment *container,
                    const Func<RectF(const FragmentOverflowClip &)> &clipRect) const noexcept;

    /// @brief The border boxes of @p node's fragments, or the boxes of its text, in the view.
    /// @see https://drafts.csswg.org/cssom-view/#dom-element-getclientrects
    KRYS_NODISCARD SmallList<QuadF, 1> QuadsOf(const Node &node) const noexcept;

    /// @brief The boxes of the characters of @p text from @p start to @p end in the view, or if those are
    /// the same, of the place between two.
    /// @see https://drafts.csswg.org/cssom-view/#dom-range-getclientrects
    KRYS_NODISCARD List<QuadF> QuadsOfText(const Text &text, uint64 start, uint64 end) const noexcept;

  private:
    struct Walk;

    /// @brief What places fragments, until all of them have been.
    UniquePtr<Walk> _walk;
    mutable bool _isAllPlaced {false};
  };
}
