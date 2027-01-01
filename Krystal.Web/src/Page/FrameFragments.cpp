#include "Krystal.Web/Page/FrameFragments.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Animation/Timelines/AnimationTimelinesController.hpp"
#include "Krystal.Web/BoxLayout/Block/BlockUpdate.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/SVG/SVGLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Resolution/StyleDifference.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Ranges/AbstractRange.hpp"
#include "Krystal.Web/DOM/Ranges/SimpleRange.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/DOM/Types/LayoutMark.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/Page/ChangedArea.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/HitTesting/FragmentHitTest.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarPainting.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/Placement/CaretPlacement.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/SelectionBounds.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief How far overlay scrollbars like @p scrollbar have faded in. An area's fade together.
    KRYS_NODISCARD float OverlayOpacityOf(const Scrollbar *scrollbar) noexcept
    {
      return scrollbar && scrollbar->IsOverlayScrollbar() ? scrollbar->Opacity() : 1.f;
    }

    /// @brief What keeps how far @p box is scrolled, if it's that of an element that's scrolled.
    KRYS_NODISCARD const ScrollableArea *ScrollableAreaOf(const layout::Box &box,
                                                          const layout::BoxTree &tree) noexcept
    {
      const auto *element = tree.GeneratingElement(box);
      const auto *renderer = element ? DynamicDowncast<RenderBox>(element->Renderer()) : nullptr;
      const auto *layer = renderer && renderer->HasLayer() ? renderer->Layer() : nullptr;
      const ScrollableArea *area = layer ? layer->GetScrollableArea() : nullptr;
      if (const auto *listBox = renderer ? DynamicDowncast<RenderListBox>(*renderer) : nullptr)
      {
        area = listBox;
      }
      const auto *scroller = area ? element->ExistingScroller() : nullptr;
      return scroller ? scroller : area;
    }

    void CollectScrolledBoxesInSVG(const layout::SVGFragment &svg, const layout::BoxTree &tree,
                                   List<const layout::Box *> &boxes) noexcept;

    /// @brief Gathers the boxes under @p fragment that may be scrolled.
    void CollectScrolledBoxes(const layout::BoxFragment &fragment, const layout::BoxTree &tree,
                              List<const layout::Box *> &boxes) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        const auto &box = *child.GeneratingBox;
        if (box.IsScrollContainer() || ScrollableAreaOf(box, tree))
        {
          boxes.push_back(&box);
        }
        if (child.SVG)
        {
          CollectScrolledBoxesInSVG(child.SVG->Content, tree, boxes);
        }
        CollectScrolledBoxes(child, tree, boxes);
      }
    }

    /// @brief Does the same with the boxes in the `<foreignObject>`s in @p svg.
    void CollectScrolledBoxesInSVG(const layout::SVGFragment &svg, const layout::BoxTree &tree,
                                   List<const layout::Box *> &boxes) noexcept
    {
      if (svg.ForeignContent)
      {
        CollectScrolledBoxes(*svg.ForeignContent, tree, boxes);
      }
      for (const auto &child : svg.Children)
      {
        CollectScrolledBoxesInSVG(child, tree, boxes);
      }
    }
  }

  namespace
  {
    /// @brief Gathers the boxes in @p fragment, and its own, that show scrollbars or canvases, or could.
    void CollectScrollers(const layout::BoxFragment &fragment, const layout::BoxTree &tree,
                          List<const layout::Box *> &scrollers) noexcept
    {
      using css::computed::Overflow;
      const auto scrolls = [](Overflow overflow)
      {
        return overflow == Overflow::Auto || overflow == Overflow::Scroll;
      };
      const auto &box = *fragment.GeneratingBox;
      if (const auto &style = box.Style(); scrolls(style.OverflowX()) || scrolls(style.OverflowY())
                                           || Is<HTMLCanvasElement>(tree.GeneratingElement(box)))
      {
        scrollers.push_back(&box);
      }
      for (const auto &child : fragment.Children)
      {
        CollectScrollers(child, tree, scrollers);
      }
    }

    /// @brief Gathers those that are in @p root, the initial containing block's.
    void CollectScrollersOnPage(const layout::BoxFragment &root, const layout::BoxTree &tree,
                                List<const layout::Box *> &scrollers) noexcept
    {
      for (const auto &child : root.Children)
      {
        CollectScrollers(child, tree, scrollers);
      }
    }

    KRYS_NODISCARD bool IsInOrIs(const layout::Box &box, const layout::Box &container) noexcept
    {
      const auto *around = &box;
      while (around != &container && !Is<layout::InitialContainingBlock>(*around))
      {
        around = &around->Parent();
      }
      return around == &container;
    }

    /// @brief Only for assertions.
    KRYS_MAYBE_UNUSED KRYS_NODISCARD bool AreScrollersOnPage(Span<const layout::Box *const> scrollers,
                                                             const layout::BoxFragment &root,
                                                             const layout::BoxTree &tree) noexcept
    {
      List<const layout::Box *> onPage;
      CollectScrollersOnPage(root, tree, onPage);
      return std::ranges::all_of(onPage, [&](const layout::Box *box)
                                 { return std::ranges::contains(scrollers, box); })
             && std::ranges::all_of(scrollers, [&](const layout::Box *box)
                                    { return std::ranges::contains(onPage, box); });
    }

    /// @brief Only for assertions.
    KRYS_MAYBE_UNUSED KRYS_NODISCARD bool AreLayeredScrollers(const painting::LayeredScrollers &found,
                                                              Span<const layout::Box *const> scrollers,
                                                              const layout::BoxFragment &root,
                                                              const layout::BoxTree &tree) noexcept
    {
      auto now = painting::LayeredScrollers {};
      painting::FindLayeredScrollers(tree, root, scrollers, now);
      return found.IsSame(now);
    }
  }

  namespace
  {
    KRYS_NODISCARD layout::BoxTree BuildBoxTree(Document &document, UniquePtr<layout::BoxTree> previous,
                                                bool laysOutSkippedContent) noexcept
    {
      auto tree = layout::BoxTree::Build(document, krys::move(previous));
      if (laysOutSkippedContent)
      {
        tree.LayOutSkippedContent();
      }
      return tree;
    }

    /// @brief The root element of @p document if it's an `<svg>`.
    KRYS_NODISCARD const SVGSvgElement *SVGRootOf(const Document &document) noexcept
    {
      const auto *element = DynamicDowncast<SVGElement>(document.DocumentElement().get());
      return element ? DynamicDowncast<SVGSvgElement>(*element) : nullptr;
    }

    KRYS_NODISCARD SizeI ImageSizeOf(const Document &document) noexcept
    {
      const auto *svg = SVGRootOf(document);
      return svg ? svg->ImageSize() : SizeI {};
    }
  }

  FrameFragments::FrameFragments(Document &document, LayoutSize viewportSize,
                                 UniquePtr<layout::BoxTree> previous, bool laysOutSkippedContent) noexcept
      : _tree(BuildBoxTree(document, krys::move(previous), laysOutSkippedContent)),
        _root(layout::LayoutBoxTree(_tree, viewportSize,
                                    document.View() ? document.View()->FrameScaleFactor() : 1.f)),
        _viewportSize(viewportSize), _pageScale(document.View() ? document.View()->FrameScaleFactor() : 1.f),
        _imageSize(ImageSizeOf(document))
  {
    painting::RecordPaintedBounds(_root);
    _tree.KeepFragments(_root);
  }

  namespace
  {
    /// @brief Lists the elements in and under @p node that need repainting.
    /// @return Whether none of them needs more than that.
    KRYS_NODISCARD bool ListElementsToRepaint(Node &node, List<Element *> &elements) noexcept
    {
      const auto marks = node.LayoutMarks();
      if (marks.contains(dom::LayoutMark::NeedsLayout) || marks.contains(dom::LayoutMark::NeedsBoxes))
      {
        return false;
      }
      auto *element = DynamicDowncast<Element>(node);
      if (element && marks.contains(dom::LayoutMark::NeedsRepaint))
      {
        elements.push_back(element);
      }
      if (!marks.contains(dom::LayoutMark::DescendantChanged))
      {
        return true;
      }
      const auto listChildren = [&](const ContainerNode &container)
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          if (!ListElementsToRepaint(*child, elements))
          {
            return false;
          }
        }
        return true;
      };
      const auto *shadowRoot = element ? dom::TreeTraversal::GetShadowRoot(*element) : nullptr;
      const auto *container = DynamicDowncast<ContainerNode>(node);
      return (!shadowRoot || listChildren(*shadowRoot)) && (!container || listChildren(*container));
    }
  }

  namespace
  {
    /// @brief Whether nothing that @p box is in is drawn from more than what's where it is, as blurred.
    KRYS_NODISCARD bool IsPaintedWhereItIs(const layout::Box &box) noexcept
    {
      for (const auto *around = &box; !Is<layout::InitialContainingBlock>(*around);
           around = &around->Parent())
      {
        const auto &style = around->Style();
        // A layer's filter is of what's painted, not in it.
        if ((!style.Filter().IsNone()
             && !(painting::IsOwnFragmentPiece(*around) && painting::LayerFiltersOf(style)))
            || css::computed::HasMask(style))
        {
          return false;
        }
      }
      return true;
    }

    /// @brief The node of the innermost box around @p box that may have a layer of its own that it's in.
    KRYS_NODISCARD Node *LayerOwnerOf(const layout::Box &box) noexcept
    {
      for (const auto *around = &box; !Is<layout::InitialContainingBlock>(*around);
           around = &around->Parent())
      {
        if (painting::IsOwnFragmentPiece(*around))
        {
          return around->GeneratingNode();
        }
        if (painting::IsInTopLayer(*around))
        {
          break;
        }
      }
      return nullptr;
    }
  }

  namespace
  {
    /// @brief Whether a box whose style was @p before and is @p after only paints its own decorations and
    /// text otherwise: what's in it isn't faded, clipped, moved, blended or put in another order.
    KRYS_NODISCARD bool OnlyChangesItself(const css::ComputedStyle &before,
                                          const css::ComputedStyle &after) noexcept
    {
      auto difference = css::GetDifference(before, after);
      if (before.BoxShadow() != after.BoxShadow() || before.OutlineWidth() != after.OutlineWidth()
          || before.OutlineStyle() != after.OutlineStyle() || before.OutlineOffset() != after.OutlineOffset())
      {
        // Only the render tree lays out what's painted further out of its box.
        auto asFarOut = css::ComputedStyle::Clone(after);
        asFarOut.SetBoxShadow(before.BoxShadow());
        asFarOut.SetOutlineWidth(before.OutlineWidth());
        asFarOut.SetOutlineStyle(before.OutlineStyle());
        asFarOut.SetOutlineOffset(before.OutlineOffset());
        difference = css::GetDifference(before, asFarOut);
      }
      // Its pseudo-elements' boxes are styled with it, and may be what's changed.
      return difference.Result <= css::StyleDifferenceResult::RepaintIfText
             && difference.ContextSensitiveProperties.empty() && !before.HasCachedPseudoStyles()
             && !after.HasCachedPseudoStyles();
    }

    /// @brief Whether all that differs between @p before and @p after is what a box's own layer does.
    /// @brief Whether a box styled as @p after is as much of a layer as it was as @p before, in the same
    /// place among them, and has the same ones in it. Neither may lay it out otherwise.
    KRYS_NODISCARD bool KeepsPlaceInLayers(const css::ComputedStyle &before,
                                           const css::ComputedStyle &after) noexcept
    {
      const auto isPlain = [](const css::ComputedStyle &style)
      {
        return style.Perspective().IsNone() && style.OverflowX() == css::computed::Overflow::Visible
               && style.OverflowY() == css::computed::Overflow::Visible && !style.HasCachedPseudoStyles();
      };
      return isPlain(before) && isPlain(after) && before.UsedZIndex() == after.UsedZIndex()
             && css::computed::HasTransformRelatedProperty(before)
                  == css::computed::HasTransformRelatedProperty(after)
             && before.MixBlendMode() == after.MixBlendMode() && before.OffsetPath() == after.OffsetPath()
             && before.Filter().IsNone() == after.Filter().IsNone();
    }

    KRYS_NODISCARD bool OnlyChangesLayer(const css::ComputedStyle &before,
                                         const css::ComputedStyle &after) noexcept
    {
      using enum css::StyleDifferenceContextSensitiveProperty;
      const auto difference = css::GetDifference(before, after);
      auto others = difference.ContextSensitiveProperties;
      others.Remove(Opacity);
      others.Remove(Transform);
      if (painting::LayerFiltersOf(before) && painting::LayerFiltersOf(after))
      {
        others.Remove(Filter);
      }
      return difference.Result <= css::StyleDifferenceResult::RecompositeLayer && others.empty()
             && !difference.ContextSensitiveProperties.empty();
    }
  }

  Maybe<Region> FrameFragments::PaintedAreaOf(const Element &element, const FrameView &view) noexcept
  {
    auto area = ChangedArea::None();
    AddFragmentsOf(element, view, area);
    const auto isKnown = !area.IsAll() && !area.RepaintsUnlayered() && area.RepaintedLayers().empty();
    return isKnown ? Maybe<Region>(area.Region()) : null;
  }

  namespace
  {
    /// @brief Adds the layers of boxes' own in @p fragment, as they've moved in it.
    void AddLayersIn(const layout::BoxFragment &fragment, ChangedArea &changedArea) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        if (!child.HoldsLayers && !painting::IsLayerFragment(child))
        {
          continue;
        }
        if (auto *owner = painting::IsOwnFragmentPiece(*child.GeneratingBox)
                            ? child.GeneratingBox->GeneratingNode()
                            : nullptr)
        {
          changedArea.AddRepaintedLayer(owner);
        }
        AddLayersIn(child, changedArea);
      }
    }
  }

  namespace
  {
    /// @brief How far past what's highlighted in @p document its highlights' styles may have it paint, as
    /// with shadows, if there are any.
    KRYS_NODISCARD float HighlightReachIn(const Document &document) noexcept
    {
      constexpr auto Reach = 64.f;
      const auto isUsed = [](const HighlightRegistry *registry)
      {
        return registry && !registry->IsEmpty();
      };
      return isUsed(document.HighlightRegistryIfExists())
                 || isUsed(document.FragmentHighlightRegistryIfExists())
               ? Reach
               : 0.f;
    }
  }

  List<FrameFragments::ShownHighlight> FrameFragments::HighlightsIn(const Document &document) noexcept
  {
    List<ShownHighlight> highlights;
    for (const auto *registry :
         {document.HighlightRegistryIfExists(), document.FragmentHighlightRegistryIfExists()})
    {
      if (!registry)
      {
        continue;
      }
      size_t order = 0;
      for (const auto &name : registry->HighlightNames())
      {
        const auto *highlight = registry->Get(name);
        if (!highlight)
        {
          continue;
        }
        for (const auto &range : highlight->HighlightRanges())
        {
          auto shown = dom::CreateSimpleRange(range->Range());
          if (std::is_gt(dom::TreeOrder<dom::TreeType::ComposedTree>(shown.Start, shown.End)))
          {
            std::swap(shown.Start, shown.End);
          }
          highlights.push_back({krys::move(shown), highlight, highlight->Priority(), order});
        }
        ++order;
      }
    }
    return highlights;
  }

  void FrameFragments::AddFragmentsOf(const Element &element, const FrameView &view, ChangedArea &changedArea,
                                      bool isOnlyItself) noexcept
  {
    const auto &placement = PlacementIn(view);
    for (const auto &placed : placement.FragmentsOf(element))
    {
      AddPlaced(placed, placement, changedArea, isOnlyItself);
    }
  }

  void FrameFragments::AddPlaced(const painting::PlacedFragment &placed,
                                 const painting::FragmentPlacement &placement, ChangedArea &changedArea,
                                 bool isOnlyItself) noexcept
  {
    const auto &fragment = *placed.Fragment;
    const auto &box = *fragment.GeneratingBox;
    if (box.IsDocumentBox() || painting::CanvasBackgroundBox(_root) == &box)
    {
      // The canvas takes its background, and is all around what's in layers.
      changedArea.AddRepaintedLayer(nullptr);
    }
    if (fragment.HoldsLayers && !isOnlyItself)
    {
      AddLayersOf(fragment, placement, changedArea);
    }
    auto *owner = LayerOwnerOf(box);
    // What's on a line, in SVG or a table's column is in its block's bounds.
    const auto *container = &placed;
    if (!placed.IsBox())
    {
      const auto around = placement.FragmentsOf(box);
      const auto it = std::ranges::find(around, &fragment, &painting::PlacedFragment::Fragment);
      container = it != around.end() && it->IsBox() ? &*it : nullptr;
    }
    // A table paints borders that its cells share, and what's filtered or masked as it's painted may show
    // elsewhere than where it is.
    if (!container || !fragment.PaintedBounds || fragment.RareData().CollapsedBorder
        || !IsPaintedWhereItIs(box))
    {
      changedArea.AddRepaintedLayer(owner);
      return;
    }
    auto bounds = RectF(*fragment.PaintedBounds);
    bounds.Inflate(HighlightReachIn(_tree.GetDocument()));
    bounds.MoveBy(container->Rect.Location());
    const auto inView = EnclosingRectI(placement.ToView(*container, bounds).BoundingBox());
    if (inView.IsEmpty() && !bounds.IsEmpty())
    {
      // It's in something shrunk to nothing, whose layer may show it again without painting it.
      changedArea.AddRepaintedLayer(owner);
      return;
    }
    changedArea.AddIn(inView, owner);
  }

  void FrameFragments::AddLayersOf(const layout::BoxFragment &fragment,
                                   const painting::FragmentPlacement &placement,
                                   ChangedArea &changedArea) noexcept
  {
    if (fragment.SVG || std::ranges::any_of(fragment.Lines, &layout::LineFragment::HoldsLayers))
    {
      changedArea.AddRepaintedLayer(LayerOwnerOf(*fragment.GeneratingBox));
    }
    for (const auto &child : fragment.Children)
    {
      const auto isLayer = painting::IsLayerFragment(child);
      if (!isLayer && !child.HoldsLayers)
      {
        continue;
      }
      const auto &box = *child.GeneratingBox;
      if (painting::IsOwnFragmentPiece(box))
      {
        changedArea.AddRepaintedLayer(LayerOwnerOf(box));
        AddLayersIn(child, changedArea);
        continue;
      }
      if (!isLayer)
      {
        AddLayersOf(child, placement, changedArea);
        continue;
      }
      const auto fragments = placement.FragmentsOf(box);
      if (fragments.empty())
      {
        changedArea.AddRepaintedLayer(LayerOwnerOf(box));
        AddLayersIn(child, changedArea);
      }
      for (const auto &placed : fragments)
      {
        AddPlaced(placed, placement, changedArea, false);
      }
    }
  }

  const layout::BoxFragment *FrameFragments::LayeredScroller(const Node &scroller) const noexcept
  {
    const auto it = std::ranges::find_if(_layeredScrollers, [&](const auto &layered)
                                         { return layered.first->GeneratingNode() == &scroller; });
    return it == _layeredScrollers.end() ? nullptr : it->second;
  }

  Maybe<LayoutSize> FrameFragments::LayeredScrollOffset(const Node &scroller,
                                                        const FrameView &view) const noexcept
  {
    const auto *fragment = LayeredScroller(scroller);
    if (!fragment)
    {
      return null;
    }
    const auto states = ScrollStatesIn(view);
    return painting::FragmentScrollOffset(*fragment->GeneratingBox,
                                          {.Tree = &_tree, .ScrollStates = &states});
  }

  HashMap<const Node *, LayoutSize> FrameFragments::StickyOffsetsIn(const FrameView &view) const noexcept
  {
    HashMap<const Node *, LayoutSize> byNode;
    const auto found = _placement ? Maybe<layout::StickyOffsets> {}
                                  : painting::StickyOffsetsIn(_tree, _root, ScrollStatesIn(view));
    if (const auto &offsets = _placement ? _placement->KnownStickyOffsets() : found)
    {
      for (const auto &[fragment, offset] : *offsets)
      {
        byNode.insert_or_assign(fragment->GeneratingBox->GeneratingNode(), offset);
      }
    }
    return byNode;
  }

  void FrameFragments::PaintLayeredScrollbars(GraphicsContext &context, const Node &scroller,
                                              const LayoutRect &borderBox,
                                              const FrameView &view) const noexcept
  {
    if (const auto *fragment = LayeredScroller(scroller))
    {
      const auto states = ScrollStatesIn(view);
      painting::PaintFragmentScrollbars(context, *fragment, borderBox,
                                        {.Tree = &_tree, .ScrollStates = &states});
    }
  }

  bool FrameFragments::ScrollsTogether(const FrameView &view) const noexcept
  {
    // FIXME: Pages that are zoomed: what layers paint would have to be as sharp as that is.
    return view.FrameScaleFactor() == 1;
  }

  bool FrameFragments::TakesAreas(const FrameView &view, ChangedArea &changedArea) noexcept
  {
    if (!_shownState || changedArea.IsAll())
    {
      return !changedArea.IsAll();
    }
    // What's been scrolled in it is in other places than what was added before it was.
    const auto *page = &_tree.Root();
    const auto states = ScrollStatesIn(view);
    const auto addScrolled = [&](const auto &scrolls, const auto &others)
    {
      for (const auto &[box, scrolled] : scrolls)
      {
        const auto other = others.find(box);
        if (box != page && (other == others.end() || !(other->second == scrolled)))
        {
          AddContentOf(*box, view, changedArea);
        }
      }
    };
    addScrolled(states, _shownState->ScrollStates);
    addScrolled(_shownState->ScrollStates, states);
    return !changedArea.IsAll() && MoveAreas(view, changedArea);
  }

  bool FrameFragments::MoveAreas(const FrameView &view, ChangedArea &changedArea) noexcept
  {
    const auto scroll = view.GetScrollPosition();
    if (scroll == _areaScroll)
    {
      return true;
    }
    if (!ScrollsTogether(view))
    {
      changedArea.AddAll();
      return false;
    }
    changedArea.AddMoved(_areaScroll - scroll);
    _areaScroll = scroll;
    return true;
  }

  void FrameFragments::AddChangedState(const FrameView &view, ChangedArea &changedArea) noexcept
  {
    const auto &document = _tree.GetDocument();
    auto state = ShownState {.ScrollStates = ScrollStatesIn(view),
                             .Carets = CaretsIn(view).Carets,
                             .Selection = document.Selection().PaintedRange(),
                             .IsSelectionActive = document.Selection().IsFocusedAndActive(),
                             .ViewScroll = view.GetScrollPosition(),
                             .Highlights = HighlightsIn(document)};
    if (_shownState)
    {
      (void)MoveAreas(view, changedArea);
    }
    _areaScroll = state.ViewScroll;
    for (const auto &[caret, colour] : PlacedCaretsIn(view))
    {
      auto area = EnclosingRectI(PlacementIn(view).ToView(*caret.Placed, caret.Rect).BoundingBox());
      area.Inflate(1);
      state.CaretAreas.push_back(area);
    }
    if (state.Selection)
    {
      // What fills the gaps in it goes to the edges of its blocks, and its style may have shadows.
      constexpr auto Reach = 64.f;
      auto area = painting::SelectionBoundsIn(PlacementIn(view), state.Selection->first,
                                              state.Selection->second, false);
      area.SetX(0);
      area.SetWidth(static_cast<float>(view.FrameRect().Width()));
      area.InflateY(Reach);
      state.SelectionArea = EnclosingRectI(area);
    }
    const auto documentElement = document.DocumentElement();
    const auto hasScrolled = _shownState && _shownState->ViewScroll != state.ViewScroll;
    if (!_shownState || (hasScrolled && (!ScrollsTogether(view) || !documentElement)))
    {
      changedArea.AddAll();
      _shownState = krys::move(state);
      return;
    }
    if (hasScrolled)
    {
      // The page's layer scrolls it, with all that's in it.
      changedArea.AddLayer(const_cast<Element &>(*documentElement));
      const auto moved = _shownState->ViewScroll - state.ViewScroll;
      for (auto &area : _shownState->CaretAreas)
      {
        area.Move(moved);
      }
      _shownState->SelectionArea.Move(moved);
      if (const auto page = state.ScrollStates.find(&_tree.Root()); page != state.ScrollStates.end())
      {
        _shownState->ScrollStates.insert_or_assign(page->first, page->second);
      }
    }
    const auto &last = *_shownState;
    if (last.Carets != state.Carets || last.CaretAreas != state.CaretAreas)
    {
      for (const auto *areas : {&last.CaretAreas, &std::as_const(state.CaretAreas)})
      {
        for (const auto &area : *areas)
        {
          changedArea.Add(area);
        }
      }
    }
    if (last.Selection != state.Selection || last.SelectionArea != state.SelectionArea
        || last.IsSelectionActive != state.IsSelectionActive)
    {
      changedArea.Add(last.SelectionArea);
      changedArea.Add(state.SelectionArea);
    }
    // Those that say so have marked what they're on, but not where a range has moved with what it's in.
    const auto addHighlights = [&](const List<ShownHighlight> &highlights, const List<ShownHighlight> &others)
    {
      for (const auto &highlight : highlights)
      {
        if (std::ranges::contains(others, highlight))
        {
          continue;
        }
        for (const auto &node : dom::IntersectingNodes(highlight.Range))
        {
          if (const auto *box = _tree.BoxOf(node))
          {
            changedArea.AddRepaintedLayer(LayerOwnerOf(*box));
          }
        }
      }
    };
    addHighlights(state.Highlights, last.Highlights);
    addHighlights(last.Highlights, state.Highlights);
    const auto addScrolled = [&](const auto &states, const auto &others)
    {
      for (const auto &[box, scrolled] : states)
      {
        const auto other = others.find(box);
        if (other == others.end() || !(other->second == scrolled))
        {
          AddScrolled(*box, view, changedArea);
        }
      }
    };
    addScrolled(state.ScrollStates, last.ScrollStates);
    addScrolled(last.ScrollStates, state.ScrollStates);
    _shownState = krys::move(state);
  }

  void FrameFragments::AddScrollbarsOf(const FrameView &view, ChangedArea &changedArea) noexcept
  {
    for (const auto *scrollbar : {view.VerticalScrollbar(), view.HorizontalScrollbar()})
    {
      if (scrollbar)
      {
        changedArea.AddScrollbar(scrollbar->FrameRect());
      }
    }
  }

  void FrameFragments::AddScrolled(const layout::Box &box, const FrameView &view,
                                   ChangedArea &changedArea) noexcept
  {
    if (auto *element = _layeredScrollers.contains(&box) ? _tree.GeneratingElement(box) : nullptr)
    {
      changedArea.AddScrolled(const_cast<Element &>(*element));
      return;
    }
    AddContentOf(box, view, changedArea);
  }

  void FrameFragments::AddContentOf(const layout::Box &box, const FrameView &view,
                                    ChangedArea &changedArea) noexcept
  {
    const auto &placement = PlacementIn(view);
    const auto fragments = placement.FragmentsOf(box);
    if (Is<layout::InitialContainingBlock>(box))
    {
      // The page's layer scrolls it, and only its scrollbars may have faded.
      if (view.FrameScaleFactor() == 1 && ScrollbarTheme::Theme().UsesOverlayScrollbars())
      {
        AddScrollbarsOf(view, changedArea);
        return;
      }
      changedArea.AddAll();
      return;
    }
    auto *owner = LayerOwnerOf(box);
    if (fragments.empty() || !IsPaintedWhereItIs(box))
    {
      changedArea.AddRepaintedLayer(owner);
    }
    for (const auto &placed : fragments)
    {
      AddLayersIn(*placed.Fragment, changedArea);
      // What scrolls in it is clipped to it, as are its scrollbars.
      const auto area = EnclosingRectI(placement.ToView(placed, placed.Rect).BoundingBox());
      changedArea.AddIn(area, owner);
    }
  }

  bool FrameFragments::Restyle(Document &document, ChangedArea &changedArea) noexcept
  {
    List<Element *> elements;
    auto restyled = layout::RestyledBoxes {};
    if (!ListElementsToRepaint(document, elements))
    {
      return false;
    }
    if (elements.empty())
    {
      return true;
    }
    changedArea.SetIsRestyled();
    const auto *view = document.View();
    List<Element *> onlyLayers;
    List<Element *> onlyThemselves;
    auto keepsLayers = true;
    // Only painted otherwise, they scroll as they did.
    auto keepsScrollTree = _scrollTree != nullptr;
    SmallList<Pair<const layout::Box *, bool>, 8> stackingBefore;
    for (auto *element : elements)
    {
      const auto *box = _tree.BoxOf(*element);
      const auto *style = element->BoxStyle() ? element->BoxStyle() : element->ExistingComputedStyle();
      keepsLayers = keepsLayers && box && style && KeepsPlaceInLayers(box->Style(), *style);
      keepsScrollTree = keepsScrollTree && box && style
                        && box->Style().ScrollSnapAlign() == style->ScrollSnapAlign()
                        && _scrollTree->IsApartFrom(*element);
      if (keepsLayers)
      {
        stackingBefore.emplace_back(box, painting::EstablishesStackingContext(*box));
      }
      if (box && style && painting::IsOwnFragmentPiece(*box) && LayerOwnerOf(*box) == element
          && OnlyChangesLayer(box->Style(), *style))
      {
        onlyLayers.push_back(element);
        changedArea.AddLayer(*element);
      }
      else if (box && style && OnlyChangesItself(box->Style(), *style))
      {
        onlyThemselves.push_back(element);
      }
      else
      {
        keepsLayers = false;
      }
    }
    const auto addElements = [&]
    {
      if (!view || !TakesAreas(*view, changedArea))
      {
        changedArea.AddAll();
      }
      for (const auto *element : elements)
      {
        if (!changedArea.IsAll() && !std::ranges::contains(onlyLayers, element))
        {
          AddFragmentsOf(*element, *view, changedArea, std::ranges::contains(onlyThemselves, element));
        }
      }
    };
    addElements();
    if (!_tree.Restyle(elements, &restyled))
    {
      return false;
    }
    keepsLayers = keepsLayers
                  && std::ranges::none_of(
                    stackingBefore, [](const auto &before)
                    { return painting::EstablishesStackingContext(*before.first) != before.second; });
    if (!keepsLayers)
    {
      _knownContexts.Forget();
    }
    if (!keepsLayers || !onlyThemselves.empty())
    {
      // What's painted of them otherwise may be over what scrolls.
      _hasFoundScrollers = false;
    }
    // Outlines and shadows reach as far as their styles say.
    painting::RecordPaintedBounds(_root, restyled.Boxes);
    for (const auto *box : restyled.Boxes)
    {
      const auto *element = DynamicDowncast<layout::ElementBox>(*box);
      auto *kept = element ? element->ExistingCachedLayout() : nullptr;
      if (!kept)
      {
        continue;
      }
      for (auto *item : {kept->LaidOutItem.get(), kept->StretchedItem.get()})
      {
        if (!item || !item->LaidOut.HasContent)
        {
          continue;
        }
        painting::RecordPaintedBounds(item->LaidOut.Fragment, restyled.Boxes);
        item->LaidOut.Fragment.HasPaintedBounds = false;
      }
    }
    // Fragments that have stuck are copies, with the bounds they had.
    if (restyled.MayMoveContent || restyled.AreTransformed || (_placement && _placement->HasStuckFragments()))
    {
      DropPlacement();
    }
    if (!keepsScrollTree || restyled.MayMoveContent)
    {
      DropScrollTree();
    }
    addElements();
    return true;
  }

  namespace
  {
    /// @brief What's marked for more than its style.
    struct ChangedPlaces
    {
      /// @brief The outermost `<svg>`s with changes in them but none of their own.
      List<Element *> SVGs;

      /// @brief The outermost of the other nodes that need boxes or laying out.
      List<Node *> Nodes;
    };

    void ListChangedPlaces(Node &node, ChangedPlaces &places) noexcept
    {
      const auto marks = node.LayoutMarks();
      if (marks.contains(dom::LayoutMark::NeedsLayout) || marks.contains(dom::LayoutMark::NeedsBoxes))
      {
        places.Nodes.push_back(&node);
        return;
      }
      if (!marks.contains(dom::LayoutMark::DescendantChanged))
      {
        return;
      }
      auto *element = DynamicDowncast<Element>(node);
      if (const auto *svg = element ? DynamicDowncast<SVGElement>(*element) : nullptr;
          svg && svg->IsOutermostSVGSVGElement())
      {
        if (marks.contains(dom::LayoutMark::NeedsRepaint))
        {
          places.Nodes.push_back(&node);
        }
        else
        {
          places.SVGs.push_back(element);
        }
        return;
      }
      const auto listChildren = [&](ContainerNode &container)
      {
        for (auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          ListChangedPlaces(*child, places);
        }
      };
      if (auto *shadowRoot = element ? dom::TreeTraversal::GetShadowRoot(*element) : nullptr)
      {
        listChildren(*shadowRoot);
      }
      if (auto *container = DynamicDowncast<ContainerNode>(node))
      {
        listChildren(*container);
      }
    }
  }

  bool FrameFragments::Update(Document &document, ChangedArea &changedArea) noexcept
  {
    auto places = ChangedPlaces {};
    ListChangedPlaces(document, places);
    if (const auto *view = document.View())
    {
      std::erase_if(places.SVGs,
                    [&](Element *svg)
                    {
                      const auto isLeft = CanLeaveOutdated(*svg, *view);
                      if (isLeft)
                      {
                        svg->ClearLayoutMarks();
                        if (!std::ranges::contains(_outdatedSVGs, svg, &WeakPtr<Element>::get))
                        {
                          _outdatedSVGs.push_back(CreateWeakPtr<Element>(svg));
                        }
                      }
                      return isLeft;
                    });
    }
    if (!places.SVGs.empty() && !UpdateSVGs(places.SVGs, document, changedArea))
    {
      return false;
    }
    if (!places.Nodes.empty() && !UpdateInPlace(places.Nodes, document, changedArea))
    {
      return false;
    }
    if (!Restyle(document, changedArea))
    {
      return false;
    }
    if (_outdatedSVGs.empty())
    {
      return true;
    }
    // Something else may use what's in them now.
    List<Element *> outdated;
    for (const auto &svg : _outdatedSVGs)
    {
      if (svg && _tree.BoxOf(*svg))
      {
        outdated.push_back(svg.get());
      }
    }
    if (!layout::IsUsedOutsideSVGs(_root, _tree, outdated))
    {
      return true;
    }
    _outdatedSVGs.clear();
    return UpdateSVGs(outdated, document, changedArea);
  }

  namespace
  {
    /// @brief Whether anything marked in @p node may need other boxes than it has.
    KRYS_NODISCARD bool MayNeedBoxes(const Node &node) noexcept
    {
      const auto marks = node.LayoutMarks();
      if (marks.contains(dom::LayoutMark::NeedsBoxes))
      {
        return true;
      }
      const auto *container = DynamicDowncast<ContainerNode>(node);
      if (!container || !marks.contains(dom::LayoutMark::DescendantChanged))
      {
        return false;
      }
      // What a `<use>` shows is in one.
      const auto *element = DynamicDowncast<Element>(node);
      if (const auto *shadowRoot = element ? dom::TreeTraversal::GetShadowRoot(*element) : nullptr;
          shadowRoot && MayNeedBoxes(*shadowRoot))
      {
        return true;
      }
      for (const auto *child = container->FirstChild(); child; child = child->NextSibling())
      {
        if (MayNeedBoxes(*child))
        {
          return true;
        }
      }
      return false;
    }

    KRYS_NODISCARD bool HoldsForeignContent(const layout::SVGFragment &svg) noexcept
    {
      return svg.ForeignContent || std::ranges::any_of(svg.Children, HoldsForeignContent);
    }
  }

  bool FrameFragments::IsCloseToView(const Element &svg, const FrameView &view) noexcept
  {
    const auto &placement = PlacementIn(view);
    const auto size = SizeF(view.FrameRect().Size());
    const auto near = RectF(-size.Width() / 2, -size.Height() / 2, size.Width() * 2, size.Height() * 2);
    return std::ranges::any_of(
      placement.FragmentsOf(svg), [&](const painting::PlacedFragment &placed)
      { return placement.ToView(placed, placed.Rect).BoundingBox().Intersects(near); });
  }

  bool FrameFragments::CanLeaveOutdated(Element &svg, const FrameView &view) noexcept
  {
    const auto *box = _tree.BoxOf(svg);
    // One that's inline clips what it shows too.
    if (!box || !css::computed::IsNonVisibleOverflow(box->Style().OverflowX())
        || !css::computed::IsNonVisibleOverflow(box->Style().OverflowY()) || MayNeedBoxes(svg))
    {
      return false;
    }
    const auto placed = PlacementIn(view).FragmentsOf(svg);
    if (placed.size() != 1 || !placed.front().IsBox() || !placed.front().Fragment->SVG
        || HoldsForeignContent(placed.front().Fragment->SVG->Content) || IsCloseToView(svg, view))
    {
      return false;
    }
    auto *const only = &svg;
    return !layout::IsUsedOutsideSVGs(_root, _tree, {&only, 1});
  }

  bool FrameFragments::UpdateOutdatedSVGs(const Document &document, ChangedArea &changedArea,
                                          const Node *asked) noexcept
  {
    const auto *view = document.View();
    if (_outdatedSVGs.empty() || !view)
    {
      return true;
    }
    List<Element *> due;
    std::erase_if(_outdatedSVGs,
                  [&](const WeakPtr<Element> &outdated)
                  {
                    auto *svg = outdated.get();
                    if (!svg || !_tree.BoxOf(*svg))
                    {
                      return true;
                    }
                    const auto isDue =
                      (asked && dom::TreeQueries::IsShadowIncludingInclusiveAncestor(*svg, *asked))
                      || IsCloseToView(*svg, *view);
                    if (isDue)
                    {
                      due.push_back(svg);
                    }
                    return isDue;
                  });
    if (due.empty() || UpdateSVGs(due, document, changedArea))
    {
      return true;
    }
    for (auto *svg : due)
    {
      svg->MarkForLayout(dom::LayoutMark::NeedsBoxes);
    }
    return false;
  }

  bool FrameFragments::UpdateSVGs(Span<Element *const> svgs, const Document &document,
                                  ChangedArea &changedArea) noexcept
  {
    // Whether anything in them blends may have changed.
    _knownContexts.ForgetEffects();
    const auto *view = document.View();
    const auto addAreas = [&]
    {
      if (!view || !TakesAreas(*view, changedArea))
      {
        changedArea.AddAll();
        return;
      }
      for (const auto *user : layout::SVGUsersOf(_root, _tree, svgs))
      {
        changedArea.AddRepaintedLayer(LayerOwnerOf(*user));
      }
      for (const auto *svg : svgs)
      {
        if (!changedArea.IsAll())
        {
          AddFragmentsOf(*svg, *view, changedArea);
        }
      }
    };
    addAreas();
    auto isDone = true;
    auto isAnyDone = false;
    List<UniquePtr<layout::ElementBox>> replaced;
    for (auto *svg : svgs)
    {
      if (!_tree.BoxOf(*svg))
      {
        // It isn't rendered, or what it's in isn't.
        svg->ClearLayoutMarks();
        continue;
      }
      auto &svgElement = Downcast<SVGSvgElement>(Downcast<SVGElement>(*svg));
      if (MayNeedBoxes(*svg) || !_tree.RestyleSVGContent(svgElement))
      {
        auto old = _tree.ReplaceSVGContent(svgElement);
        if (!old)
        {
          isDone = false;
          break;
        }
        replaced.push_back(krys::move(old));
      }
      isAnyDone = true;
      svg->ClearLayoutMarks();
    }
    if (!isAnyDone)
    {
      return isDone;
    }
    DropPlacement();
    if (_scrollTree
        && !std::ranges::all_of(svgs, [&](const Element *svg) { return _scrollTree->IsApartFrom(*svg); }))
    {
      DropScrollTree();
    }
    layout::LayOutChangedSVGs(_root, _tree, svgs);
    addAreas();
    return isDone;
  }

  RectI FrameFragments::InViewOf(LayoutRect area, const FrameView &view) const noexcept
  {
    area.Move(-DocumentScrollIn(view).X(), -DocumentScrollIn(view).Y());
    auto shown = ToView(view).MapRect(RectF(area));
    shown.Move(_root.ScrollbarSpace.Left().ToFloat(), 0.f);
    shown.Inflate(HighlightReachIn(_tree.GetDocument()));
    return EnclosingRectI(shown);
  }

  bool FrameFragments::UpdateInPlace(Span<Node *const> marked, const Document &document,
                                     ChangedArea &changedArea) noexcept
  {
    const auto overflowBefore = _root.ScrollableOverflow;
    const auto shownScrolls = ShownScrolls();
    List<InPlaceArea> areas;
    auto blocks = layout::UpdatedBlocks {};
    const auto areUpdated = std::ranges::all_of(marked,
                                                [&](Node *node)
                                                {
                                                  // It may have been in the block of one before.
                                                  return node->LayoutMarks().empty()
                                                         || UpdateInPlace(*node, document, areas, blocks);
                                                });
    // Those that could be stay as they are now.
    layout::SettleUpdatedBlocks(_tree, _root, blocks);
    SetShownScrolls(shownScrolls);
    const auto *view = document.View();
    if (blocks.Moved)
    {
      if (_hasFoundScrollers
          && (!blocks.Moved->Area || blocks.Moved->Area->Intersects(_foundScrollers.Reach)))
      {
        _layeredScrollers.clear();
        _hasFoundScrollers = false;
      }
      // It's in the layers that those that have grown are in.
      auto &moved = areas.emplace_back();
      moved.Layers = krys::move(blocks.Moved->Layers);
      moved.InView = view && blocks.Moved->Area ? Maybe<RectI>(InViewOf(*blocks.Moved->Area, *view)) : null;
      for (const auto &area : areas)
      {
        for (auto *owner : area.Around)
        {
          if (area.HasGrown && !std::ranges::contains(moved.Around, owner))
          {
            moved.Around.push_back(owner);
          }
        }
      }
    }
    if (!areas.empty() && (!view || !TakesAreas(*view, changedArea)))
    {
      changedArea.AddAll();
    }
    else
    {
      for (const auto &[inView, around, layers, hasGrown] : areas)
      {
        for (auto *owner : around)
        {
          inView ? changedArea.AddIn(*inView, owner) : changedArea.AddRepaintedLayer(owner);
        }
        for (auto *owner : layers)
        {
          changedArea.AddRepaintedLayer(owner);
        }
      }
      if (view && _root.ScrollableOverflow != overflowBefore)
      {
        AddScrollbarsOf(*view, changedArea);
      }
    }
    return areUpdated && layout::KeepsScrollbars(_root, overflowBefore, _viewportSize, _pageScale);
  }

  bool FrameFragments::UpdateInPlace(Node &marked, const Document &document, List<InPlaceArea> &areas,
                                     layout::UpdatedBlocks &blocks) noexcept
  {
    // It's in the nearest block, whose lines it may be on; but that may do more than move what's after it,
    // and what it's in not.
    Element *changedIn = nullptr;
    // Trying a block that it can't be done in changes nothing.
    auto scrollTree = krys::move(_scrollTree);
    for (auto *node = &marked; node; node = node->ParentInComposedTree())
    {
      auto *element = DynamicDowncast<Element>(*node);
      const auto *box = element ? DynamicDowncast<layout::ElementBox>(_tree.BoxOf(*element)) : nullptr;
      if (!box || !_tree.LastBlockOf(*box))
      {
        continue;
      }
      DropPlacement();
      const auto sizeOf = [&]
      {
        const auto *changedBox = DynamicDowncast<layout::ElementBox>(_tree.BoxOf(*element));
        const auto *block = changedBox ? _tree.LastBlockOf(*changedBox) : nullptr;
        return block ? Maybe<LayoutSize>(block->Fragment->BorderBoxRect.Size()) : null;
      };
      const auto sizeBefore = sizeOf();
      auto change = layout::InPlaceChange {};
      SmallList<const layout::Box *, 8> scrollersIn;
      auto isInScroller = false;
      if (_hasScrollers)
      {
        for (const auto *scroller : _scrollers)
        {
          if (IsInOrIs(*scroller, *box))
          {
            scrollersIn.push_back(scroller);
          }
          isInScroller = isInScroller || IsInOrIs(*box, *scroller);
        }
      }
      if (!layout::UpdateBlockInPlace(_tree, _root, *element, _viewportSize, blocks, &change, &changedIn))
      {
        continue;
      }
      const auto isSameSize = sizeBefore && sizeBefore == sizeOf();
      if (scrollTree && isSameSize && scrollTree->IsApartFrom(*element))
      {
        // Nothing that scrolls is of another size or in another place.
        _scrollTree = krys::move(scrollTree);
      }
      else if (scrollTree)
      {
        _spareScrollTree = krys::move(scrollTree);
      }
      // What else is marked in the block was only laid out again as it was.
      (changedIn ? changedIn : element)->ClearLayoutMarks();
      // Only those in it may be others now, and only what's in one or may be over one makes a difference to
      // which layers can scroll.
      auto keepsScrollers = _hasFoundScrollers && change.KeepsLayers && change.Area
                            && !change.Area->Intersects(_foundScrollers.Reach) && !isInScroller
                            && scrollersIn.empty();
      if (_hasScrollers)
      {
        std::erase_if(_scrollers, [&](const layout::Box *scroller)
                      { return std::ranges::contains(scrollersIn, scroller); });
        const auto *updated = DynamicDowncast<layout::ElementBox>(_tree.BoxOf(*element));
        const auto *block = updated ? _tree.LastBlockOf(*updated) : nullptr;
        const auto others = _scrollers.size();
        if (block)
        {
          CollectScrollers(*block->Fragment, _tree, _scrollers);
        }
        _hasScrollers = block != nullptr;
        keepsScrollers = keepsScrollers && block && _scrollers.size() == others;
      }
      if (!keepsScrollers)
      {
        _layeredScrollers.clear();
        _hasFoundScrollers = false;
      }
      if (!change.KeepsLayers)
      {
        _knownContexts.Forget();
      }
      _scrolledBoxes = null;
      const auto *view = document.View();
      auto &shownArea = areas.emplace_back();
      shownArea.Layers = krys::move(change.Layers);
      shownArea.InView = view && change.Area ? Maybe<RectI>(InViewOf(*change.Area, *view)) : null;
      const auto sizeAfter = sizeOf();
      const auto isSameHeight = sizeBefore && sizeAfter && sizeBefore->Height() == sizeAfter->Height();
      shownArea.HasGrown = !isSameHeight;
      // What's in it with layers is apart. What a box that grows moves may be outside the layer that it's in,
      // if there is one.
      for (auto *around = LayerOwnerOf(*_tree.BoxOf(*element));;)
      {
        shownArea.Around.push_back(around);
        const auto *aroundBox = around && !isSameHeight ? _tree.BoxOf(*Downcast<Element>(around)) : nullptr;
        if (!aroundBox)
        {
          break;
        }
        around = LayerOwnerOf(aroundBox->Parent());
      }
      return true;
    }
    return false;
  }

  List<Pair<const Element *, painting::FragmentScrollState>> FrameFragments::ShownScrolls() const noexcept
  {
    List<Pair<const Element *, painting::FragmentScrollState>> scrolls;
    if (_shownState)
    {
      for (const auto &[box, state] : _shownState->ScrollStates)
      {
        if (const auto *element = _tree.GeneratingElement(*box))
        {
          scrolls.push_back({element, state});
        }
      }
    }
    return scrolls;
  }

  void FrameFragments::SetShownScrolls(
    const List<Pair<const Element *, painting::FragmentScrollState>> &scrolls) noexcept
  {
    if (!_shownState)
    {
      return;
    }
    auto states = painting::FragmentScrollStates {};
    if (const auto page = _shownState->ScrollStates.find(&_tree.Root());
        page != _shownState->ScrollStates.end())
    {
      states.insert(*page);
    }
    for (const auto &[element, state] : scrolls)
    {
      if (const auto *box = _tree.BoxOf(*element))
      {
        states.insert_or_assign(box, state);
      }
    }
    _shownState->ScrollStates = krys::move(states);
  }

  FrameFragments::Last FrameFragments::TakeLast() noexcept
  {
    auto last = Last {.Places = LayoutPlaces(_root),
                      .Scrolls = ShownScrolls(),
                      .AreaScroll = _areaScroll,
                      .Overflow = _root.ScrollableOverflow,
                      .ScrollbarSpace = _root.ScrollbarSpace};
    if (_shownState)
    {
      if (const auto page = _shownState->ScrollStates.find(&_tree.Root());
          page != _shownState->ScrollStates.end())
      {
        last.PageScroll = page->second;
      }
    }
    last.Shown = std::exchange(_shownState, null);
    return last;
  }

  void FrameFragments::AddChangesSince(Last last, const FrameView &view, ChangedArea &changedArea) noexcept
  {
    _shownState = krys::move(last.Shown);
    if (_shownState)
    {
      _shownState->ScrollStates.clear();
      if (last.PageScroll)
      {
        _shownState->ScrollStates.insert_or_assign(&_tree.Root(), *last.PageScroll);
      }
      SetShownScrolls(last.Scrolls);
    }
    _areaScroll = last.AreaScroll;
    if (!_shownState || last.ScrollbarSpace != _root.ScrollbarSpace || !TakesAreas(view, changedArea))
    {
      changedArea.AddAll();
      return;
    }
    const auto scroll = DocumentScrollIn(view);
    const auto toView = ToView(view);
    const auto reach = HighlightReachIn(_tree.GetDocument());
    const Func<void(const LayoutRect &)> addArea = [&](const LayoutRect &area)
    {
      auto shown = RectF(area);
      shown.Move(static_cast<float>(-scroll.X()), static_cast<float>(-scroll.Y()));
      shown = toView.MapRect(shown);
      shown.Move(_root.ScrollbarSpace.Left().ToFloat(), 0.f);
      shown.Inflate(reach);
      changedArea.AddIn(EnclosingRectI(shown), nullptr);
    };
    const Func<void(Node *)> addLayer = [&](Node *owner)
    {
      changedArea.AddRepaintedLayer(owner);
    };
    last.Places.FindChanges(_root, {addArea, addLayer});
    changedArea.SetIsRestyled();
    if (last.Overflow != _root.ScrollableOverflow)
    {
      AddScrollbarsOf(view, changedArea);
    }
  }

  bool FrameFragments::IsFor(LayoutSize viewportSize, float pageScale) const noexcept
  {
    return _viewportSize == viewportSize && _pageScale == pageScale
           && _imageSize == ImageSizeOf(_tree.GetDocument());
  }

  bool FrameFragments::LayOutIn(LayoutSize viewportSize, const Document &document,
                                ChangedArea &changedArea) noexcept
  {
    // What's in these is laid out with the page.
    List<Element *> outdated;
    for (const auto &svg : _outdatedSVGs)
    {
      if (svg && _tree.BoxOf(*svg))
      {
        outdated.push_back(svg.get());
      }
    }
    if (!outdated.empty() && !UpdateSVGs(outdated, document, changedArea))
    {
      return false;
    }
    _outdatedSVGs.clear();
    changedArea.AddAll();
    DropPlacement();
    DropScrollTree();
    _knownContexts.Forget();
    _layeredScrollers.clear();
    _hasFoundScrollers = false;
    _hasScrollers = false;
    _scrolledBoxes = null;
    _shownState = null;
    _areaScroll = {};
    _viewportSize = viewportSize;
    _pageScale = document.View() ? document.View()->FrameScaleFactor() : 1.f;
    if (const auto *svg = SVGRootOf(document))
    {
      _imageSize = svg->ImageSize();
      _tree.SizeImageRoot(*svg);
    }
    _tree.CacheSVGReferences(_root.RareData().BoxEffects);
    _tree.StartNextLayout();
    _root = {};
    _root = layout::LayoutBoxTree(_tree, viewportSize, _pageScale);
    painting::RecordPaintedBounds(_root);
    _tree.KeepFragments(_root);
    return true;
  }

  UniquePtr<layout::BoxTree> FrameFragments::TakeBoxes() noexcept
  {
    // Their boxes, which the next ones would take, are out of date.
    for (const auto &svg : _outdatedSVGs)
    {
      if (svg)
      {
        svg->MarkForLayout(dom::LayoutMark::NeedsBoxes);
      }
    }
    _outdatedSVGs.clear();
    DropPlacement();
    DropScrollTree();
    _tree.SetLastFragments(krys::move(_root));
    return CreateUnique<layout::BoxTree>(krys::move(_tree));
  }

  FrameFragments::~FrameFragments() noexcept = default;

  const painting::FragmentPlacement &FrameFragments::PlacementIn(const FrameView &view) noexcept
  {
    // Animations' time stands still for what's done in a frame, or in answer to an event, which may go on
    // using what it was given.
    const auto *document = view.Frame().Document();
    auto *timelines = document ? document->TimelinesController() : nullptr;
    const auto now = timelines ? timelines->CurrentTime() : null;
    if (_placement && _placement->IsForNow() && _placedAt != now)
    {
      DropPlacement();
    }
    if (!_placement)
    {
      _placedAt = now;
      if (_sparePlacement)
      {
        _placement = krys::move(_sparePlacement);
        _placement->PlaceAgain(_root, ScrollStatesIn(view), ToView(view));
      }
      else
      {
        _placement =
          CreateUnique<painting::FragmentPlacement>(_tree, _root, ScrollStatesIn(view), ToView(view));
      }
    }
    return *_placement;
  }

  const ScrollTree &FrameFragments::ScrollContainersIn(const FrameView &view) noexcept
  {
    if (!_scrollTree)
    {
      const auto &placement = PlacementIn(view);
      if (_spareScrollTree)
      {
        _spareScrollTree->FindAgain(_tree, _root, placement);
        _scrollTree = krys::move(_spareScrollTree);
      }
      else
      {
        _scrollTree = CreateUnique<ScrollTree>(_tree, _root, placement);
      }
    }
    return *_scrollTree;
  }

  void FrameFragments::DropPlacement() noexcept
  {
    if (_placement)
    {
      _placement->Forget();
      _sparePlacement = krys::move(_placement);
    }
  }

  void FrameFragments::DropScrollTree() noexcept
  {
    if (_scrollTree)
    {
      _spareScrollTree = krys::move(_scrollTree);
    }
  }

  painting::FragmentScrollStates FrameFragments::ScrollStatesIn(const FrameView &view) const noexcept
  {
    if (!_scrolledBoxes)
    {
      CollectScrolledBoxes(_root, _tree, _scrolledBoxes.emplace());
    }
    painting::FragmentScrollStates scrollStates;
    for (const auto *box : *_scrolledBoxes)
    {
      const auto *area = ScrollableAreaOf(*box, _tree);
      if (!area)
      {
        continue;
      }
      const auto position = area->GetScrollPosition();
      const auto opacity =
        OverlayOpacityOf(area->VerticalScrollbar() ? area->VerticalScrollbar() : area->HorizontalScrollbar());
      if (position != ScrollPosition {} || opacity != 1.f)
      {
        scrollStates.insert_or_assign(box, painting::FragmentScrollState {position, opacity});
      }
    }
    const auto *scrollbar = view.VerticalScrollbar() ? view.VerticalScrollbar() : view.HorizontalScrollbar();
    scrollStates.insert_or_assign(
      _root.GeneratingBox.get(),
      painting::FragmentScrollState {DocumentScrollIn(view), OverlayOpacityOf(scrollbar)});
    return scrollStates;
  }

  RectI FrameFragments::DocumentRect() const noexcept
  {
    auto rect = _root.ScrollableOverflow;
    auto view = LayoutRect(LayoutPoint {}, _root.BorderBoxRect.Size());
    const auto &scrollbars = _root.ScrollbarSpace;
    view.Move(scrollbars.Left(), scrollbars.Top());
    view.Contract({scrollbars.Left() + scrollbars.Right(), scrollbars.Top() + scrollbars.Bottom()});
    rect.UniteEvenIfEmpty(view);
    auto scaled = RectF(SnappedRectI(rect));
    scaled.Scale(_pageScale);
    return RectI(scaled);
  }

  ScrollPosition FrameFragments::DocumentScrollIn(const FrameView &view) const noexcept
  {
    auto scale = view.FrameScaleFactor();
    return scale == 1 ? view.GetScrollPosition()
                      : FlooredPointI(PointF(view.GetScrollPosition()).Scaled(1 / scale));
  }

  AffineTransform FrameFragments::ToView(const FrameView &view) const noexcept
  {
    auto toView = AffineTransform {};
    if (auto scale = view.FrameScaleFactor(); scale != 1)
    {
      // Less what's left of how far the view is scrolled, which isn't always whole pixels of the document.
      toView.Translate(PointF(DocumentScrollIn(view)).Scaled(scale) - PointF(view.GetScrollPosition()));
      toView.Scale(scale);
    }
    return toView;
  }

  bool FrameFragments::HitTest(const HitTestRequest &request, const HitTestLocation &location,
                               HitTestResult &result, const FrameView &view) noexcept
  {
    auto pointInView = location.TransformedPoint() - ToSizeF(PointF(view.GetScrollPosition()));
    auto inDocument = location;
    if (auto scale = view.FrameScaleFactor(); scale != 1)
    {
      // A point's a pixel large, whatever the scale.
      auto toDocument = AffineTransform {}.Scale(1 / scale);
      auto point = toDocument.MapPoint(location.TransformedPoint());
      inDocument = location.IsRectBasedTest()
                     ? HitTestLocation(point, toDocument.MapQuad(location.TransformedRect()))
                     : HitTestLocation(LayoutPoint(point));
    }
    return painting::HitTestFragmentTree(_tree, _root, ScrollStatesIn(view), PlacementIn(view), request,
                                         inDocument, pointInView, result);
  }

  List<Pair<painting::PlacedCaret, Colour>> FrameFragments::PlacedCaretsIn(const FrameView &view) noexcept
  {
    List<Pair<painting::PlacedCaret, Colour>> carets;
    auto &frame = view.Frame();
    for (const auto &position :
         {_tree.GetDocument().Selection().ShownCaret(), frame.GetDragCaretController().ShownCaretIn(frame)})
    {
      if (position.IsNull())
      {
        continue;
      }
      auto caret = painting::CaretAt(PlacementIn(view), position.DeepEquivalent(), position.GetAffinity());
      if (caret && !caret->Rect.IsEmpty())
      {
        carets.push_back({*caret, CaretBase::CaretColourIn(*position.DeepEquivalent().DeprecatedNode())});
      }
    }
    return carets;
  }

  painting::FragmentCarets FrameFragments::CaretsIn(const FrameView &view) noexcept
  {
    auto carets = painting::FragmentCarets {};
    for (const auto &[caret, colour] : PlacedCaretsIn(view))
    {
      carets.Root = &PlacementIn(view).Root();
      carets.Carets.push_back(
        {caret.Container, caret.SVGText, caret.SVGText ? caret.Rect : caret.RectInContainer, colour});
    }
    return carets;
  }

  void FrameFragments::PaintPart(GraphicsContext &context, const FrameView &view, float deviceScaleFactor,
                                 const painting::PaintedPart &part) noexcept
  {
    GraphicsContextStateSaver stateSaver(context);
    context.Translate(_root.ScrollbarSpace.Left().ToFloat(), 0.f);
    painting::PaintFragmentTree(_tree, _root, context, ScrollStatesIn(view), deviceScaleFactor, ToView(view),
                                {}, {}, nullptr, nullptr, nullptr, nullptr, &part);
  }

  void FrameFragments::Paint(GraphicsContext &context, const FrameView &view, float deviceScaleFactor,
                             painting::FragmentPieceRecorder *pieces) noexcept
  {
    // Under the scrollbars too, which the document has no room for.
    auto base = view.IsTransparent() ? Colour() : view.BaseBackgroundColor();
    if (base.IsVisible())
    {
      context.FillRect(RectF(RectI({}, view.FrameRect().Size())), base);
    }
    // The document starts past a scrollbar or gutter on the left.
    GraphicsContextStateSaver stateSaver(context);
    context.Translate(_root.ScrollbarSpace.Left().ToFloat(), 0.f);
    const auto scrollStates = ScrollStatesIn(view);
    if (pieces && !_hasFoundScrollers)
    {
      if (!_hasScrollers)
      {
        _scrollers.clear();
        CollectScrollersOnPage(_root, _tree, _scrollers);
        _hasScrollers = true;
      }
      krys_debug_assert_msg(AreScrollersOnPage(_scrollers, _root, _tree),
                            "a box that may scroll has been added or removed without its being noted");
      painting::FindLayeredScrollers(_tree, _root, _scrollers, _foundScrollers);
      _hasFoundScrollers = true;
    }
    krys_debug_assert_msg(!pieces || AreLayeredScrollers(_foundScrollers, _scrollers, _root, _tree),
                          "something that decides what layers scroll has changed without its being noted");
    _knownContexts.UpdateScrolled(scrollStates);
    // This may need where they are, as may what's known of that.
    auto carets = CaretsIn(view);
    painting::PaintFragmentTree(_tree, _root, context, scrollStates, deviceScaleFactor, ToView(view), base,
                                krys::move(carets), pieces, pieces ? &_foundScrollers : nullptr,
                                pieces ? &_knownContexts : nullptr,
                                _placement ? &_placement->KnownStickyOffsets() : nullptr);
    if (pieces && !pieces->SkipsPage())
    {
      _layeredScrollers.clear();
      for (const auto *fragment : _foundScrollers.Fragments)
      {
        // Something around one may be drawn as a whole.
        if (const auto *box = fragment->GeneratingBox.get(); std::ranges::contains(pieces->Scrollers(), box))
        {
          _layeredScrollers.insert_or_assign(box, fragment);
        }
      }
    }
  }
}
