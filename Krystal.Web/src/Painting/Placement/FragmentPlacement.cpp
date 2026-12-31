#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Positioned/AnchorScroll.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/CSS/Transforms/Used/Perspective.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/Effects/TransformOperationData.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"
#include "Krystal.Web/Painting/Layers/StackingContexts.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include <algorithm>
#include <functional>
#include <iterator>
#include <ranges>
#include <utility>

namespace krys::web::painting
{
  namespace
  {
    /// @brief Whether scrolling moves a box under @p fragment, or on its lines.
    KRYS_NODISCARD bool HasStickyFragments(const layout::BoxFragment &fragment) noexcept
    {
      if (fragment.HoldsOnlyFlow)
      {
        return false;
      }
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox->IsStickyPositioned())
          {
            return true;
          }
        }
      }
      return std::ranges::any_of(
        fragment.Children, [](const layout::BoxFragment &child)
        { return layout::IsMovedByScrolling(*child.GeneratingBox) || HasStickyFragments(child); });
    }

    /// @brief How far @p scrollStates have the content of a box scrolled.
    KRYS_NODISCARD layout::BoxScrollOffset
      ScrollOffsetsFrom(const FragmentScrollStates &scrollStates) noexcept
    {
      return [&scrollStates](const layout::Box &box)
      {
        const auto it = scrollStates.find(&box);
        return it == scrollStates.end()
                 ? LayoutSize {}
                 : LayoutSize(LayoutUnit(it->second.Position.X()), LayoutUnit(it->second.Position.Y()));
      };
    }
  }

  Maybe<layout::BoxFragment> WithStuckFragments(const layout::BoxTree &tree, const layout::BoxFragment &root,
                                                const FragmentScrollStates &scrollStates,
                                                const Maybe<LayoutRect> &viewport) noexcept
  {
    if (!HasStickyFragments(root))
    {
      return null;
    }
    auto stuck = root;
    const auto scrollOffset = ScrollOffsetsFrom(scrollStates);
    layout::ApplyStickyPositions(stuck, scrollOffset, viewport);
    layout::ApplyAnchoredOffsets(tree, stuck, scrollOffset);
    return stuck;
  }

  Maybe<layout::StickyOffsets> StickyOffsetsIn(const layout::BoxTree &tree, const layout::BoxFragment &root,
                                               const FragmentScrollStates &scrollStates) noexcept
  {
    layout::StickyOffsets offsets;
    layout::StickyAncestors ancestors;
    const auto scrollOffset = ScrollOffsetsFrom(scrollStates);
    const auto isAll = layout::FindStickyOffsets(root, root.BorderBoxRect, ancestors, root.BorderBoxRect,
                                                 scrollOffset, offsets);
    if (isAll)
    {
      layout::AddAnchoredOffsets(tree, root, scrollOffset, offsets);
    }
    return isAll ? Maybe<layout::StickyOffsets>(krys::move(offsets)) : null;
  }

  const layout::Box &PlacedFragment::GeneratingBox() const noexcept
  {
    if (Item)
    {
      return *Item->GeneratingBox;
    }
    if (Column)
    {
      return *Column->GeneratingBox;
    }
    return SVG ? static_cast<const layout::Box &>(*SVG->GeneratingBox) : *Fragment->GeneratingBox;
  }

  bool PlacedFragment::IsPastBoxEnd() const noexcept
  {
    if (!IsBox() || Fragment->IsFirstForBox || Fragment->IsLastForBox)
    {
      return false;
    }
    const auto &size = Fragment->BorderBoxRect;
    return (Fragment->GeneratingBox->GetWritingMode().IsHorizontal() ? size.Height() : size.Width()) == 0;
  }

  const FragmentPlacement *PlacementOf(const Node &node) noexcept
  {
    auto *view = node.NodeDocument().View();
    return view ? view->PlacementFor(node) : nullptr;
  }

  namespace
  {
    /// @brief The effects of @p box, if its layer runs any that transform it, so that its style is from when
    /// that took over.
    KRYS_NODISCARD Maybe<css::Styleable> TransformedByLayer(const layout::Box &box) noexcept
    {
      const auto styleable = StyleableOf(box);
      return styleable && styleable->GetKeyframeEffectStack()
                 && styleable->IsRunningAcceleratedTransformRelatedAnimation()
               ? styleable
               : null;
    }
  }

  Maybe<TransformationMatrix> FragmentTransformOf(const layout::BoxFragment &fragment,
                                                  const LayoutRect &borderBox, const layout::Box *parent,
                                                  const LayoutRect &parentBorderBox,
                                                  const MotionPathData *motionPath) noexcept
  {
    const auto moving = TransformedByLayer(*fragment.GeneratingBox);
    const auto animated = moving ? moving->ComputeAnimatedStyle() : nullptr;
    const auto &style = animated ? *animated : fragment.GeneratingBox->Style();
    auto isTransformed = css::computed::AffectsTransform(style);
    auto hasPerspective = parent && !parent->Style().Perspective().IsNone();
    if (!isTransformed && !hasPerspective)
    {
      return null;
    }
    auto matrix = TransformationMatrix {};
    if (hasPerspective)
    {
      const auto &parentStyle = parent->Style();
      auto origin = css::TransformResolver::ComputePerspectiveOrigin(parentStyle, RectF(parentBorderBox));
      auto perspective = TransformationMatrix {};
      perspective.ApplyPerspective(css::used::Perspective(parentStyle));
      matrix.Translate(origin.X(), origin.Y());
      matrix *= perspective;
      matrix.Translate(-origin.X(), -origin.Y());
    }
    matrix.Translate(borderBox.X().ToDouble(), borderBox.Y().ToDouble());
    if (isTransformed)
    {
      auto data = TransformOperationData(RectF(TransformReferenceBoxOf(fragment, style.TransformBox())));
      data.Zoom = style.UsedZoomForLength();
      if (motionPath)
      {
        data.MotionPathData = *motionPath;
      }
      matrix *= css::TransformResolver::ComputeTransform(style, data);
    }
    return matrix;
  }

  /// @brief Places what's under one fragment tree's root.
  struct FragmentPlacement::Walk
  {
    /// @brief Where a fragment's content is.
    struct Content
    {
      /// @brief Its border box's top left, less how far it's scrolled, in its space.
      LayoutPoint Offset;

      /// @brief Its border box's top left in the document, if nothing's scrolled or transformed.
      LayoutPoint LayoutOffset;

      /// @brief How far what it's in has stuck.
      LayoutSize Sticky {};

      size_t Space {0};

      /// @brief The innermost of what clips it.
      Maybe<size_t> Clip {};

      /// @brief What it's in, but for anonymous boxes, and that's border box in its space.
      const layout::BoxFragment *Parent {nullptr};
      LayoutRect ParentBorderBox {};
    };

    FragmentPlacement &Placement;

    /// @brief How far the viewport is scrolled, which boxes fixed to it don't move by.
    LayoutSize ViewportScroll {};

    LayoutRect Viewport {};

    HashMap<const layout::BoxFragment *, MotionPathData> MotionPaths {};

    /// @brief The spaces that have been added, by what's transformed: they're told apart by where they are.
    HashMap<const layout::BoxFragment *, size_t> Spaces {};

    /// @brief The node that fragments are being placed for, and the boxes its boxes are in, with those; or
    /// null for all nodes that haven't been placed.
    const Node *Target {nullptr};
    SmallList<const layout::Box *, 16> PathToTarget {};

    /// @brief The box of the outermost `<svg>` that the node is in, if it's in one.
    const layout::Box *SVGOfTarget {nullptr};

    /// @brief The nodes that have been placed by themselves.
    HashSet<const Node *> PlacedAlone {};

    /// @brief How many fragments have been passed by or gone into for those.
    size_t PassedAlone {0};

    /// @brief How many of those take as long as placing one.
    constexpr static size_t PassedPerPlaced = 8;

    /// @brief Whether placing nodes by themselves has taken as long as placing all of them would.
    KRYS_NODISCARD bool HasPlacedEnoughAlone() const noexcept
    {
      return PassedAlone > Placement._tree.NodeCount() * PassedPerPlaced;
    }

    /// @brief Whether what's in @p box is to be placed.
    KRYS_NODISCARD bool IsPlaced(const layout::Box &box) const noexcept
    {
      return !Target || std::ranges::contains(PathToTarget, &box);
    }

    void Place(const layout::Box &box, PlacedFragment placed) noexcept
    {
      // A list marker's node is its list item, which has a box of its own, and a first letter's the text it's
      // of, which the text in it is placed as.
      const auto *node =
        box.IsInlineTextBox() ? FragmentTextNode(Placement._tree, box) : Placement._tree.GeneratingNode(box);
      if (node && !box.IsListMarkerBox() && box.IsInlineTextBox() == Is<Text>(*node)
          && (Target ? node == Target : !PlacedAlone.contains(node)))
      {
        auto &all = Placement._placed[node];
        if (std::exchange(all.Round, Placement._round) != Placement._round)
        {
          all.Fragments.clear();
        }
        all.Fragments.push_back(krys::move(placed));
      }
    }

    void PlaceAll() noexcept
    {
      const auto &root = *Placement._root;
      PlaceContent(root, {.Offset = root.BorderBoxRect.Location() - ViewportScroll},
                   root.BorderBoxRect.Location());
    }

    /// @brief Places the fragments of @p node by themselves.
    /// @return Whether it could: what's in a `<foreignObject>` has a tree of its own.
    KRYS_NODISCARD bool PlaceAlone(const Node &node) noexcept
    {
      const auto *placed = &node;
      for (const auto *svg = DynamicDowncast<SVGElement>(node); svg && !svg->IsOutermostSVGSVGElement();
           svg = DynamicDowncast<SVGElement>(placed))
      {
        placed = dom::TreeTraversal::ParentOrShadowHostElement(*placed);
        if (!placed)
        {
          return false;
        }
      }
      const auto &tree = Placement._tree;
      const auto *text = DynamicDowncast<Text>(node);
      const auto *only = text ? nullptr : tree.BoxOf(*placed);
      SVGOfTarget = placed == &node ? nullptr : only;
      PathToTarget.clear();
      for (const auto *box :
           text ? tree.TextBoxesOf(*text) : Span<const layout::Box *const>(&only, only ? 1 : 0))
      {
        for (; !Is<layout::InitialContainingBlock>(*box); box = &box->Parent())
        {
          if (!std::ranges::contains(PathToTarget, box))
          {
            PathToTarget.push_back(box);
          }
        }
        if (box != &tree.Root())
        {
          return false;
        }
      }
      PlacedAlone.insert(&node);
      if (!PathToTarget.empty())
      {
        Target = &node;
        PlaceAll();
        Target = nullptr;
      }
      return true;
    }

    /// @brief The scroll containers what's being placed is in.
    List<FragmentOverflowClip> Scrollers {};

    /// @brief The innermost of what clips @p box, whose parent's content @p clip clips.
    KRYS_NODISCARD Maybe<size_t> ClipOf(const layout::Box &box, Maybe<size_t> clip) const noexcept
    {
      while (clip && !OverflowClipApplies(Placement._clips[*clip].Clip, box))
      {
        clip = Placement._clips[*clip].Parent;
      }
      return clip;
    }

    KRYS_NODISCARD size_t AddClip(FragmentOverflowClip clip, const Content &content) noexcept
    {
      Placement._clips.push_back({krys::move(clip), content.Space, content.Clip});
      return Placement._clips.size() - 1;
    }

    void CollectMotionPathsUnder(const layout::BoxFragment &root) noexcept
    {
      FragmentAncestors ancestors;
      ancestors.push_back({&root, {}});
      CollectMotionPaths(ancestors, MotionPaths, 1.f);
    }

    void Forget() noexcept
    {
      MotionPaths.clear();
      Spaces.clear();
      Target = nullptr;
      PathToTarget.clear();
      SVGOfTarget = nullptr;
      PlacedAlone.clear();
      PassedAlone = 0;
      Scrollers.clear();
    }

    /// @brief Adds the space of @p child, at @p borderBox in @p parent's, and gives its index; or null if
    /// it's in the same one, as neither it nor its parent's perspective transforms it.
    /// @see https://drafts.csswg.org/css-transforms-2/#transform-rendering
    KRYS_NODISCARD Maybe<size_t> SpaceOf(const layout::BoxFragment &child, const LayoutRect &borderBox,
                                         const layout::BoxFragment &parent, const LayoutRect &parentBorderBox,
                                         size_t parentSpace) noexcept
    {
      if (auto known = Spaces.find(&child); known != Spaces.end())
      {
        return known->second;
      }
      Placement._isForNow = Placement._isForNow || TransformedByLayer(*child.GeneratingBox);
      auto motionPath = MotionPaths.find(&child);
      auto transform = FragmentTransformOf(child, borderBox, parent.GeneratingBox.get(), parentBorderBox,
                                           motionPath == MotionPaths.end() ? nullptr : &motionPath->second);
      if (!transform)
      {
        return null;
      }
      auto &matrix = *transform;
      // Unless it's in its parent's 3D space, it's flattened into its parent's plane.
      if (!css::used::Preserves3D(parent.GeneratingBox->Style()))
      {
        matrix.SetM13(0);
        matrix.SetM23(0);
        matrix.SetM33(0);
        matrix.SetM43(0);
      }
      auto toView = Placement._spaces[parentSpace];
      toView *= matrix;
      Placement._spaces.push_back(toView);
      Spaces.insert_or_assign(&child, Placement._spaces.size() - 1);
      return Placement._spaces.size() - 1;
    }

    /// @brief Places @p svg and what's in it, in the outermost `<svg>` @p root. @p toBox takes the space it's
    /// in to @p root's border box, which @p space holds.
    void PlaceSVG(const layout::SVGFragment &svg, const layout::BoxFragment &root, AffineTransform toBox,
                  const Content &content) noexcept
    {
      toBox *= svg.Transform;
      PassedAlone += Target ? svg.Children.size() : 0;
      if (Target && Placement._tree.GeneratingNode(*svg.GeneratingBox) != Target)
      {
        for (const auto &child : svg.Children)
        {
          PlaceSVG(child, root, toBox, content);
        }
        return;
      }
      auto toView = Placement._spaces[content.Space];
      toView *= TransformationMatrix(toBox);
      Placement._spaces.push_back(toView);
      auto space = Placement._spaces.size() - 1;
      if (svg.Type != layout::SVGFragmentType::Root && svg.Type != layout::SVGFragmentType::Hidden)
      {
        Place(*svg.GeneratingBox, {.Fragment = &root,
                                   .SVG = &svg,
                                   .Rect = svg.ObjectBoundingBox.value_or(RectF {}),
                                   .LayoutLocation = LayoutPoint(svg.Viewport.Location()),
                                   .StickyOffset = content.Sticky,
                                   .Space = space,
                                   .Clip = content.Clip});
      }
      if (svg.ForeignContent && !Target)
      {
        auto viewport = Viewport;
        viewport.MoveBy(-LayoutPoint(svg.Viewport.Location()));
        const auto *foreign = svg.ForeignContent.get();
        if (auto stuck = WithStuckFragments(Placement._tree, *foreign, Placement._scrollStates, viewport))
        {
          Placement._stuck.push_back(CreateUnique<layout::BoxFragment>(krys::move(*stuck)));
          foreign = Placement._stuck.back().get();
        }
        CollectMotionPathsUnder(*foreign);
        auto origin = LayoutPoint(svg.Viewport.Location());
        // Its box is placed as the SVG element's.
        for (const auto &box : foreign->Children)
        {
          auto location = origin + ToLayoutSize(box.BorderBoxRect.Location());
          PlaceContent(box,
                       {.Offset = location,
                        .LayoutOffset = location,
                        .Sticky = content.Sticky + box.StickyOffset,
                        .Space = space,
                        .Clip = content.Clip},
                       location);
        }
      }
      for (const auto &child : svg.Children)
      {
        PlaceSVG(child, root, toBox, content);
      }
    }

    /// @brief Places what's in @p fragment, whose border box's top left is at @p borderBoxLocation.
    void PlaceContent(const layout::BoxFragment &fragment, Content content,
                      LayoutPoint borderBoxLocation) noexcept
    {
      if (!content.Parent || !fragment.GeneratingBox->IsAnonymous())
      {
        content.Parent = &fragment;
        content.ParentBorderBox = LayoutRect(borderBoxLocation, fragment.BorderBoxRect.Size());
      }
      for (const auto &line : fragment.Lines)
      {
        PassedAlone += Target ? line.Items.size() : 0;
        for (const auto &item : line.Items)
        {
          const auto &box = *item.GeneratingBox;
          if (!IsPlaced(box))
          {
            continue;
          }
          // An atomic inline-level box has a fragment of its own.
          if (!box.IsInlineBox() && !box.IsInlineTextBox() && !box.IsLineBreakBox())
          {
            continue;
          }
          auto rect = RectF(item.Rect);
          if (box.IsInlineTextBox())
          {
            rect.SetLocation({item.TextLeft, item.TextTop});
          }
          rect.MoveBy(PointF(content.Offset));
          Place(box, {.Fragment = &fragment,
                      .Item = &item,
                      .Rect = rect,
                      .LayoutLocation = content.LayoutOffset + ToLayoutSize(item.Rect.Location()),
                      .StickyOffset = content.Sticky + item.StickyOffset,
                      .HoldsBlock = line.HeldBlock && box.IsInlineBox(),
                      .Space = content.Space,
                      .Clip = content.Clip});
        }
      }
      for (const auto &column : fragment.RareData().TableColumns)
      {
        auto rect = column.Rect;
        rect.MoveBy(content.Offset);
        Place(*column.GeneratingBox,
              {.Fragment = &fragment,
               .Column = &column,
               .Rect = RectF(rect),
               .LayoutLocation = content.LayoutOffset + ToLayoutSize(column.Rect.Location()),
               .StickyOffset = content.Sticky,
               .Space = content.Space,
               .Clip = content.Clip});
      }
      PassedAlone += Target ? fragment.Children.size() : 0;
      for (const auto &child : fragment.Children)
      {
        const auto &box = *child.GeneratingBox;
        if (!IsPlaced(box))
        {
          continue;
        }
        auto stuckBy = child.StickyOffset;
        auto borderBox = child.BorderBoxRect;
        if (Placement._stickyOffsets && layout::IsMovedByScrolling(box))
        {
          if (const auto it = Placement._stickyOffsets->find(&child); it != Placement._stickyOffsets->end())
          {
            stuckBy = it->second;
            borderBox.Move(stuckBy);
          }
        }
        const auto layoutOffset = content.LayoutOffset + ToLayoutSize(borderBox.Location());
        borderBox.MoveBy(content.Offset);
        // Those it's positioned outside of don't scroll it.
        borderBox.Move(UnscrolledOffsetFor(Scrollers, box));
        // Nor what's in it, which goes by where it is.
        const auto scrollerCount = Scrollers.size();
        auto scrollersAround = Maybe<List<FragmentOverflowClip>> {};
        const auto isLeft = [&](const auto &scroller)
        {
          return !OverflowClipApplies(scroller, box);
        };
        if (std::ranges::any_of(Scrollers, isLeft))
        {
          scrollersAround = Scrollers;
          std::erase_if(Scrollers, isLeft);
        }
        auto viewportScroll = ViewportScroll;
        if (box.IsFixedPositioned() && Is<layout::InitialContainingBlock>(box.OutOfFlowContainingBlock()))
        {
          borderBox.Move(ViewportScroll);
          ViewportScroll = {};
        }
        auto childContent = Content {.Offset = borderBox.Location(),
                                     .LayoutOffset = layoutOffset,
                                     .Sticky = content.Sticky + stuckBy,
                                     .Space = content.Space,
                                     .Clip = ClipOf(box, content.Clip),
                                     .Parent = content.Parent,
                                     .ParentBorderBox = content.ParentBorderBox};
        // One that's only between others is in the space of what it's in.
        const auto isBetween = box.IsAnonymous() && !css::computed::AffectsTransform(box.Style());
        if (auto space =
              isBetween ? Maybe<size_t> {}
                        : SpaceOf(child, borderBox, *content.Parent, content.ParentBorderBox, content.Space))
        {
          childContent.Space = *space;
          childContent.Offset = {};
          borderBox.SetLocation({});
        }
        if (HasClipProperty(box))
        {
          childContent.Clip = AddClip(FragmentClipPropertyOf(child, childContent.Offset), childContent);
        }
        Place(box, {.Fragment = &child,
                    .Parent = &fragment,
                    .Rect = RectF(borderBox),
                    .LayoutLocation = childContent.LayoutOffset,
                    .StickyOffset = childContent.Sticky,
                    .Space = childContent.Space,
                    .Clip = childContent.Clip});
        if (box.ClipsOverflow())
        {
          auto scrolled = Placement.ScrollOffsetOf(box);
          Scrollers.push_back(FragmentOverflowClipOf(child, childContent.Offset, scrolled));
          childContent.Clip = AddClip(Scrollers.back(), childContent);
          childContent.Offset -= scrolled;
        }
        if (child.SVG && (!Target || SVGOfTarget == &box))
        {
          auto toBox = AffineTransform {};
          toBox.Translate(PointF(childContent.Offset));
          PlaceSVG(child.SVG->Content, child, toBox, childContent);
        }
        PlaceContent(child, childContent, borderBox.Location());
        if (scrollersAround)
        {
          Scrollers = krys::move(*scrollersAround);
        }
        else if (Scrollers.size() > scrollerCount)
        {
          Scrollers.pop_back();
        }
        ViewportScroll = viewportScroll;
      }
    }
  };

  FragmentPlacement::FragmentPlacement(const layout::BoxTree &tree, const layout::BoxFragment &laidOut,
                                       FragmentScrollStates scrollStates,
                                       const AffineTransform &toView) noexcept
      : _tree(tree), _root(&laidOut), _walk(CreateUnique<Walk>(Walk {.Placement = *this}))
  {
    PlaceAgain(laidOut, krys::move(scrollStates), toView);
  }

  FragmentPlacement::~FragmentPlacement() noexcept = default;

  void FragmentPlacement::Forget() noexcept
  {
    _root = nullptr;
    _scrollStates.clear();
    _stuck.clear();
    _isForNow = false;
    _stickyOffsets = null;
    _spaces.clear();
    _clips.clear();
    _textRuns.clear();
    _isAllPlaced = false;
    _walk->Forget();
    ++_round;
    if (_placed.size() > _tree.NodeCount() * 2)
    {
      // Most are of nodes that are gone.
      _placed.clear();
    }
  }

  void FragmentPlacement::PlaceAgain(const layout::BoxFragment &laidOut, FragmentScrollStates scrollStates,
                                     const AffineTransform &toView) noexcept
  {
    Forget();
    _root = &laidOut;
    _scrollStates = krys::move(scrollStates);
    _stickyOffsets = StickyOffsetsIn(_tree, laidOut, _scrollStates);
    if (auto stuck =
          _stickyOffsets ? Maybe<layout::BoxFragment> {} : WithStuckFragments(_tree, laidOut, _scrollStates))
    {
      _stuck.push_back(CreateUnique<layout::BoxFragment>(krys::move(*stuck)));
      _root = _stuck.back().get();
    }
    _spaces.emplace_back(toView);
    _walk->ViewportScroll = ScrollOffsetOf(*_root->GeneratingBox);
    _walk->Viewport = _root->BorderBoxRect;
    _walk->CollectMotionPathsUnder(*_root);
  }

  Span<const PlacedFragment> FragmentPlacement::FragmentsOf(const Node &node) const noexcept
  {
    const auto find = [&]
    {
      const auto it = _placed.find(&node);
      return it != _placed.end() && it->second.Round == _round ? &it->second.Fragments : nullptr;
    };
    const auto *placed = find();
    if (!placed && !_isAllPlaced && !_walk->PlacedAlone.contains(&node))
    {
      if (_walk->HasPlacedEnoughAlone() || !_walk->PlaceAlone(node))
      {
        _walk->PlaceAll();
        _isAllPlaced = true;
      }
      placed = find();
    }
    return placed ? Span<const PlacedFragment>(*placed) : Span<const PlacedFragment> {};
  }

  Span<const PlacedFragment> FragmentPlacement::FragmentsOf(const layout::Box &box) const noexcept
  {
    const auto *node = _tree.GeneratingNode(box);
    return node ? FragmentsOf(*node) : Span<const PlacedFragment> {};
  }

  namespace
  {
    /// @brief The run that @p item, a text fragment on @p line of @p container, is of its node's text.
    KRYS_NODISCARD PlacedTextRun TextRunOf(const layout::BoxTree &tree, const layout::InlineFragment &item,
                                           const layout::BoxFragment &container,
                                           const layout::LineFragment *line,
                                           const PlacedFragment &placed) noexcept
    {
      auto start = tree.TextOffset(*item.GeneratingBox);
      return {.Start = static_cast<uint32>(start + item.TextStart),
              .End = static_cast<uint32>(start + item.TextEnd),
              .Container = &container,
              .Line = line,
              .Placed = &placed};
    }
  }

  LayoutSize FragmentPlacement::ScrollOffsetOf(const layout::Box &box) const noexcept
  {
    auto it = _scrollStates.find(&box);
    return it == _scrollStates.end()
             ? LayoutSize {}
             : LayoutSize(LayoutUnit(it->second.Position.X()), LayoutUnit(it->second.Position.Y()));
  }

  Span<const PlacedTextRun> FragmentPlacement::TextRunsOf(const Text &text) const noexcept
  {
    auto [cached, isNew] = _textRuns.try_emplace(&text);
    auto &runs = cached->second;
    if (!isNew)
    {
      return runs;
    }
    auto fragments = FragmentsOf(text);
    auto breaks = List<PlacedTextRun> {};
    const layout::LineFragment *line = nullptr;
    const layout::BoxFragment *container = nullptr;
    for (const auto &placed : fragments)
    {
      // They're placed line by line.
      const auto &lines = placed.Fragment->Lines;
      if (std::exchange(container, placed.Fragment) != placed.Fragment)
      {
        line = lines.data();
      }
      auto holdsIt = [&](const layout::LineFragment &other)
      {
        const auto *first = other.Items.data();
        return std::less_equal<> {}(first, placed.Item)
               && std::less<> {}(placed.Item, first + other.Items.size());
      };
      while (line != lines.data() + lines.size() && !holdsIt(*line))
      {
        ++line;
      }
      if (line == lines.data() + lines.size())
      {
        continue;
      }
      auto run = TextRunOf(_tree, *placed.Item, *container, line, placed);
      // The fragment of a line break kept in it doesn't say which it is.
      run.IsLineBreak = run.Start == run.End;
      (run.IsLineBreak ? breaks : runs).push_back(run);
    }
    const auto *element = text.ParentElement();
    auto parentFragments = element ? FragmentsOf(*element) : Span<const PlacedFragment> {};
    if (const auto *svg = parentFragments.empty() ? nullptr : parentFragments.front().SVG;
        svg && svg->TextPart.Text)
    {
      const auto &svgText = *svg->TextPart.Text;
      for (auto index = svg->TextPart.FirstRun; index < svg->TextPart.EndRun; ++index)
      {
        const auto &run = svgText.Runs[index];
        const auto &item = svgText.FragmentOf(run);
        if (FragmentTextNode(_tree, *item.GeneratingBox) == &text)
        {
          runs.push_back(
            TextRunOf(_tree, item, svgText.Block, &svgText.Block.Lines[run.Line], parentFragments.front()));
        }
      }
    }
    std::ranges::stable_sort(runs, {}, &PlacedTextRun::Start);

    // Its line breaks are those that no other run shows, in order.
    auto data = utf8_stringview(text.Data());
    auto textRunCount = runs.size();
    auto offset = size_t {0};
    auto next = breaks.begin();
    for (size_t index = 0; index <= textRunCount && next != breaks.end(); ++index)
    {
      auto end = index < textRunCount ? runs[index].Start : data.size();
      for (; offset < end && next != breaks.end(); ++offset)
      {
        if (data[offset] == u8'\n')
        {
          next->Start = static_cast<uint32>(offset);
          next->End = next->Start + 1;
          runs.push_back(*next++);
        }
      }
      offset = index < textRunCount ? runs[index].End : end;
    }
    std::ranges::stable_sort(runs, {}, &PlacedTextRun::Start);
    return runs;
  }

  QuadF FragmentPlacement::ToView(const PlacedFragment &placed, const RectF &rect) const noexcept
  {
    return _spaces[placed.Space].MapQuad(QuadF(rect));
  }

  Maybe<PointF> FragmentPlacement::FromView(const PlacedFragment &placed, PointF point) const noexcept
  {
    auto toView = _spaces[placed.Space];
    toView.Flatten();
    auto fromView = toView.Inverse();
    return fromView ? Maybe<PointF>(fromView->MapPoint(point)) : null;
  }

  RectF FragmentTextPartRect(const layout::InlineFragment &item, RectF rect, uint32 start,
                             uint32 end) noexcept
  {
    const auto &style = item.Style();
    auto isHorizontal = style.GetWritingMode().IsHorizontal();
    // Along its line, from its line-left.
    auto part =
      LayoutRect(LayoutPoint {}, LayoutSize(isHorizontal ? rect.Size() : rect.Size().TransposedSize()));
    auto length = part.Width();
    auto shapedStart = item.Shaped ? item.Shaped->Start : 0u;
    part.Move(LayoutUnit(item.Shaped ? item.Shaped->Left : 0.f), 0_lu);
    style.GetFontCascade().AdjustSelectionRectForText(item.ShapedRun(), part, shapedStart + start,
                                                      shapedStart + end);
    if (isHorizontal)
    {
      rect.Move(part.X().ToFloat(), 0.f);
      rect.SetWidth(part.Width().ToFloat());
      return rect;
    }
    // Lines that run up start from the bottom.
    auto top = style.GetWritingMode().IsLineOverLeft() ? length - part.MaxX() : part.X();
    rect.Move(0.f, top.ToFloat());
    rect.SetHeight(part.Width().ToFloat());
    return rect;
  }

  List<QuadF> FragmentPlacement::QuadsOfText(const Text &text, uint64 start, uint64 end) const noexcept
  {
    auto quads = List<QuadF> {};
    for (const auto &placed : FragmentsOf(text))
    {
      const auto &item = *placed.Item;
      auto boxStart = _tree.TextOffset(*item.GeneratingBox);
      auto itemStart = boxStart + item.TextStart;
      auto itemEnd = boxStart + item.TextEnd;
      // A collapsed range is where a caret would be, at the end of one fragment or the start of the next.
      if (start == end ? start < itemStart || start > itemEnd || !quads.empty()
                       : end <= itemStart || start >= itemEnd)
      {
        continue;
      }
      if (start <= itemStart && itemEnd <= end)
      {
        quads.push_back(ToView(placed, placed.Rect));
        continue;
      }
      // Text combined upright is one glyph wide, however much of it that is.
      if (Downcast<layout::InlineTextBox>(*item.GeneratingBox).IsCombined())
      {
        quads.push_back(ToView(placed, placed.Rect));
        continue;
      }
      auto length = static_cast<uint32>(item.Run().Length());
      auto from = FragmentTextOffset(_tree, item, start, length, 0, length);
      auto to = FragmentTextOffset(_tree, item, end, length, 0, length);
      quads.push_back(ToView(placed, FragmentTextPartRect(item, placed.Rect, from, to)));
    }
    // SVG text is placed as its element.
    const auto *element = quads.empty() ? text.ParentElement() : nullptr;
    auto parentFragments = element ? FragmentsOf(*element) : Span<const PlacedFragment> {};
    const auto *svg = parentFragments.empty() ? nullptr : parentFragments.front().SVG;
    if (!svg || !svg->TextPart.Text)
    {
      return quads;
    }
    const auto &svgText = *svg->TextPart.Text;
    for (auto index = svg->TextPart.FirstRun; index < svg->TextPart.EndRun; ++index)
    {
      const auto &run = svgText.Runs[index];
      const auto &item = svgText.FragmentOf(run);
      if (FragmentTextNode(_tree, *item.GeneratingBox) != &text)
      {
        continue;
      }
      auto runStart = _tree.TextOffset(*item.GeneratingBox) + item.TextStart;
      auto cells = Maybe<RectF> {};
      for (const auto &character : run.Characters)
      {
        if (!character.IsEllipsis && !character.IsHidden && runStart + character.Start < end
            && start < runStart + character.End)
        {
          auto cell = svgText.CellOf(run, character);
          cells = cells ? UnionRect(*cells, cell) : cell;
        }
      }
      if (cells)
      {
        quads.push_back(ToView(parentFragments.front(), *cells));
      }
    }
    return quads;
  }

  Maybe<RectF>
    FragmentPlacement::ClippedRectOf(const PlacedFragment &placed, RectF rect,
                                     const PlacedFragment *container,
                                     const Func<RectF(const FragmentOverflowClip &)> &clipRect) const noexcept
  {
    auto space = placed.Space;
    // Between the planes of two spaces, as they're seen.
    auto moveTo = [&](size_t target)
    {
      if (space == target)
      {
        return true;
      }
      auto toTarget = _spaces[target];
      toTarget.Flatten();
      auto fromView = toTarget.Inverse();
      if (!fromView)
      {
        return false;
      }
      auto toView = _spaces[space];
      toView.Flatten();
      *fromView *= toView;
      rect = fromView->MapQuad(QuadF(rect)).BoundingBox();
      space = target;
      return true;
    };
    auto isInContainer = [&](const layout::Box &box)
    {
      const auto *ancestor = &box;
      while (ancestor != &container->GeneratingBox() && !Is<layout::InitialContainingBlock>(*ancestor))
      {
        ancestor = &ancestor->Parent();
      }
      return ancestor != &box && ancestor == &container->GeneratingBox();
    };
    for (auto index = placed.Clip; index; index = _clips[*index].Parent)
    {
      const auto &clip = _clips[*index];
      if (container && !isInContainer(*clip.Clip.Box))
      {
        break;
      }
      if (!moveTo(clip.Space) || !rect.EdgeInclusiveIntersect(clipRect(clip.Clip)))
      {
        return null;
      }
    }
    if (container)
    {
      return moveTo(container->Space) ? Maybe<RectF>(rect) : null;
    }
    auto toView = _spaces[space];
    toView.Flatten();
    return toView.MapQuad(QuadF(rect)).BoundingBox();
  }

  SmallList<QuadF, 1> FragmentPlacement::QuadsOf(const Node &node) const noexcept
  {
    auto quads = SmallList<QuadF, 1> {};
    auto fragments = FragmentsOf(node);
    for (size_t index = 0; index < fragments.size(); ++index)
    {
      const auto &placed = fragments[index];
      if (placed.IsPastBoxEnd())
      {
        continue;
      }
      auto rect = placed.Rect;
      // Blocks in a row in an inline box are in one of its fragments.
      while (placed.HoldsBlock && index + 1 < fragments.size() && fragments[index + 1].HoldsBlock
             && fragments[index + 1].Fragment == placed.Fragment)
      {
        rect.UniteEvenIfEmpty(fragments[++index].Rect);
      }
      quads.push_back(ToView(placed, rect));
    }
    return quads;
  }
}
