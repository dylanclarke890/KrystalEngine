#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Maths/Geometry/Region.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/Painting/Boxes/BoxDecorations.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/FlowPainting.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarPainting.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <ranges>
#include <utility>

namespace krys::web::painting
{
  namespace
  {
    /// @brief Whether a stacking context in @p box, which @p clips are of, has boxes in it that they don't
    /// clip: it's painted as one, but only some of it scrolls.
    KRYS_NODISCARD bool HoldsGroupThatReachesOut(const layout::Box &box,
                                                 const List<FragmentOverflowClip> &clips) noexcept
    {
      const auto *element = DynamicDowncast<layout::ElementBox>(box);
      for (const auto *child = element ? element->FirstChild() : nullptr; child; child = child->NextSibling())
      {
        if (EstablishesStackingContext(*child) ? HasLayersOutsideClips(clips, *child)
                                               : HoldsGroupThatReachesOut(*child, clips))
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Whether @p fragment has content to scroll, all of which can be painted in one go.
    // FIXME: Backgrounds that scroll with it, column rules, and cells with collapsed borders.
    KRYS_NODISCARD bool CanScrollOnLayer(const layout::BoxTree &tree,
                                         const layout::BoxFragment &fragment) noexcept
    {
      using css::computed::Overflow;
      const auto &box = *fragment.GeneratingBox;
      const auto &style = box.Style();
      const auto scrolls = [](Overflow overflow)
      {
        return overflow == Overflow::Auto || overflow == Overflow::Scroll;
      };
      if (!box.ClipsOverflow() || !(scrolls(style.OverflowX()) || scrolls(style.OverflowY()))
          || !IsFragmentVisible(style) || box.IsReplacedBox() || !fragment.IsFirstForBox
          || !fragment.IsLastForBox || !fragment.PaintedBounds || fragment.SVG || fragment.RareData().Math
          || !FragmentColumnRules(fragment, {}).empty() || fragment.RareData().LegendGap
          || fragment.RareData().CollapsedBorder
          || css::HasImageWithAttachment(style.BackgroundLayers(),
                                         css::computed::FillAttachment::LocalBackground)
          || (css::computed::HasOutline(style)
              && css::ToUsed<LayoutUnit>(style.OutlineOffset(), style.UsedZoomForLength()) < 0_lu))
      {
        return false;
      }
      const auto *element = tree.GeneratingElement(box);
      const auto clip = FragmentOverflowClipOf(fragment, {});
      return element && !Is<HTMLFormControlElement>(*element)
             && !FragmentOverflowClipRect(clip).Contains(fragment.ScrollableOverflow)
             && !(fragment.HoldsLayers && HoldsGroupThatReachesOut(box, {clip}));
    }

    class LayeredScrollerFinder
    {
    private:
      /// @brief A fragment that's painted with the flow, where it is, and the one in it that's on the way.
      struct Step
      {
        const layout::BoxFragment *Fragment;
        LayoutPoint Offset;
        const layout::BoxFragment *Child;
      };

      const layout::BoxTree &_tree;
      LayeredScrollers &_found;
      SmallList<Step, 16> _steps;

      /// @brief What clips the flow that's visited, in it, and where each is.
      SmallList<std::pair<const layout::BoxFragment *, LayoutPoint>, 4> _clips;

    public:
      LayeredScrollerFinder(const layout::BoxTree &tree, Span<const layout::Box *const> scrollers,
                            LayeredScrollers &found) noexcept
          : _tree(tree), _found(found)
      {
        for (const auto *scroller : scrollers)
        {
          _found.Boxes.insert(scroller);
          for (const auto *box = &scroller->Parent();
               !Is<layout::InitialContainingBlock>(*box) && _found.BoxesAround.insert(box).second;
               box = &box->Parent())
          {
          }
        }
      }

      void FindIn(const layout::BoxFragment &root) noexcept
      {
        if (!_found.Boxes.empty())
        {
          Visit(root, {});
        }
      }

    private:
      void Visit(const layout::BoxFragment &fragment, LayoutPoint offset) noexcept
      {
        for (const auto &child : fragment.Children)
        {
          const auto &box = *child.GeneratingBox;
          const auto isScroller = _found.Boxes.contains(&box);
          if ((!isScroller && !_found.BoxesAround.contains(&box)) || box.IsRenderedLegend()
              || (!IsLayerFragment(child) && SkipsFlowChild(fragment, child, nullptr)))
          {
            continue;
          }
          // Layers know what clips them.
          const auto isLayer = IsLayerFragment(child);
          auto lastClips = isLayer ? std::exchange(_clips, {}) : decltype(_clips) {};
          auto lastSteps = isLayer ? std::exchange(_steps, {}) : decltype(_steps) {};
          if (!isLayer)
          {
            _steps.push_back({&fragment, offset, &child});
          }
          auto borderBox = child.BorderBoxRect;
          borderBox.MoveBy(offset);
          if (isScroller && IsShownByLayer(box))
          {
            _found.Canvases.insert(&child);
            AddAround(child, borderBox.Location());
          }
          const auto isOnLayer = isScroller && CanScrollOnLayer(_tree, child) && !IsOverlapped(borderBox);
          if (isOnLayer)
          {
            _found.Fragments.insert(&child);
            AddAround(child, borderBox.Location());
            // What's in it is in a flow of its own.
            auto steps = std::exchange(_steps, {});
            auto clips = std::exchange(_clips, {});
            Visit(child, borderBox.Location());
            _steps = krys::move(steps);
            _clips = krys::move(clips);
          }
          else if (!box.ClipsOverflow())
          {
            Visit(child, borderBox.Location());
          }
          else if (CanClipLayers(child))
          {
            _clips.emplace_back(&child, borderBox.Location());
            Visit(child, borderBox.Location());
            _clips.pop_back();
          }
          if (isLayer)
          {
            _steps = krys::move(lastSteps);
            _clips = krys::move(lastClips);
          }
          else
          {
            _steps.pop_back();
          }
        }
      }

      /// @brief Whether @p box is that of a canvas that the GPU draws.
      KRYS_NODISCARD bool IsShownByLayer(const layout::Box &box) const noexcept
      {
        const auto *canvas = DynamicDowncast<HTMLCanvasElement>(_tree.GeneratingElement(box));
        return canvas && canvas->RenderingContext() && canvas->RenderingContext()->DelegatesDisplay();
      }

      /// @brief Adds what @p fragment, found at @p location, is in, and what clips it.
      void AddAround(const layout::BoxFragment &fragment, LayoutPoint location) noexcept
      {
        for (const auto &step : _steps)
        {
          _found.Around.insert(step.Child);
          _found.Parents.insert(step.Fragment);
        }
        if (_clips.empty())
        {
          return;
        }
        auto &clips = _found.Clips[&fragment];
        for (const auto &[clipping, clippingLocation] : _clips)
        {
          clips.push_back({clipping, clippingLocation - location});
        }
      }

      /// @brief Whether layers in @p fragment, which clips, can be clipped as it does what's in it.
      KRYS_NODISCARD bool CanClipLayers(const layout::BoxFragment &fragment) const noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        const auto *element = _tree.GeneratingElement(box);
        return element && !Is<HTMLFormControlElement>(*element) && fragment.IsFirstForBox
               && fragment.IsLastForBox && !box.IsReplacedBox() && !fragment.RareData().LegendGap
               && !fragment.SVG && !fragment.RareData().Math;
      }

      /// @brief Whether anything in the flow that a scroll container at @p rect is in may be over it, or be
      /// painted after it if it's under it.
      KRYS_NODISCARD bool IsOverlapped(LayoutRect rect) noexcept
      {
        _found.Reach.Unite(rect);
        for (const auto &step : _steps | std::views::reverse)
        {
          const auto &fragment = *step.Fragment;
          if (const auto clip = std::ranges::find(
                _clips, step.Child, &std::pair<const layout::BoxFragment *, LayoutPoint>::first);
              clip != _clips.end())
          {
            // It may be anywhere in that, as it's scrolled.
            rect = FragmentOverflowClipRect(FragmentOverflowClipOf(*clip->first, clip->second));
            _found.Reach.Unite(rect);
          }
          const auto *child = step.Child->GeneratingBox.get();
          if (fragment.RareData().LegendGap || !fragment.RareData().CollapsedBorders.empty()
              || (!IsLayerFragment(fragment) && css::computed::HasOutline(fragment.GeneratingBox->Style())))
          {
            return true;
          }
          for (const auto &sibling : fragment.Children)
          {
            // The layers say where they are.
            if (&sibling != step.Child
                && MayPaintIn(sibling, step.Offset + ToLayoutSize(sibling.BorderBoxRect.Location()), rect))
            {
              return true;
            }
          }
          for (const auto &line : fragment.Lines)
          {
            if (line.HeldBlock.get() == child)
            {
              continue;
            }
            const auto onLine = std::ranges::find(line.Items, child, [](const layout::InlineFragment &item)
                                                  { return item.GeneratingBox.get(); });
            if (onLine == line.Items.end() ? MayPaintIn(fragment, line, step.Offset, rect)
                                           : MayPaintAfter(line, *onLine, step.Offset, rect))
            {
              return true;
            }
          }
        }
        return false;
      }
    };
  }

  void LayeredScrollers::Clear() noexcept
  {
    Fragments.clear();
    Canvases.clear();
    Around.clear();
    Parents.clear();
    Clips.clear();
    Boxes.clear();
    BoxesAround.clear();
    Reach = {};
  }

  bool LayeredScrollers::IsSame(const LayeredScrollers &other) const noexcept
  {
    const auto isInOther = [&](const auto &clips)
    {
      const auto it = other.Clips.find(clips.first);
      return it != other.Clips.end()
             && std::ranges::equal(clips.second, it->second, [](const Clip &a, const Clip &b)
                                   { return a.Fragment == b.Fragment && a.Distance == b.Distance; });
    };
    return Fragments == other.Fragments && Canvases == other.Canvases && Around == other.Around
           && Parents == other.Parents && Boxes == other.Boxes && Clips.size() == other.Clips.size()
           && std::ranges::all_of(Clips, isInOther);
  }

  void FindLayeredScrollers(const layout::BoxTree &tree, const layout::BoxFragment &root,
                            Span<const layout::Box *const> scrollers, LayeredScrollers &found) noexcept
  {
    found.Clear();
    // Overlay scrollbars are over what's in them.
    if (!ScrollbarTheme::Theme().UsesOverlayScrollbars())
    {
      LayeredScrollerFinder(tree, scrollers, found).FindIn(root);
    }
  }

  bool HoldsLayeredScroller(const layout::BoxFragment &fragment, const FragmentPaintScope &scope) noexcept
  {
    return scope.Scrollers && !scope.Scrollers->Around.empty() && scope.Scrollers->Around.contains(&fragment);
  }

  namespace
  {
    /// @brief Whether what's painted into @p context can be cut for the layers of scroll containers.
    KRYS_NODISCARD bool CanEnterScrollers(const GraphicsContext &context,
                                          const FragmentPaintScope &scope) noexcept
    {
      return scope.Scrollers && !scope.Scrollers->Fragments.empty() && scope.Pieces
             && scope.Pieces->Records(context) && (!scope.IsClippedOrTransformed || scope.LayerClips)
             && scope.Pieces->IsOnlyMoved() && !scope.Pieces->IsInWholeOwn();
    }
  }

  bool ScrollsOnLayer(const GraphicsContext &context, const layout::BoxFragment &fragment,
                      const FragmentPaintScope &scope) noexcept
  {
    return CanEnterScrollers(context, scope) && scope.ScrolledByLayer != &fragment
           && scope.Scrollers->Fragments.contains(&fragment);
  }

  const layout::BoxFragment *LayeredScrollerAround(const GraphicsContext &context,
                                                   Span<const FragmentOverflowClip> clips,
                                                   const FragmentPaintScope &scope) noexcept
  {
    if (clips.empty() || !CanEnterScrollers(context, scope))
    {
      return nullptr;
    }
    for (const auto &clip : clips)
    {
      for (const auto *fragment : scope.Scrollers->Fragments)
      {
        if (!clip.IsClipProperty && fragment->GeneratingBox.get() == clip.Box)
        {
          return fragment;
        }
      }
    }
    return nullptr;
  }

  SizeF LayerScrollOffset(LayoutSize scrolled, float deviceScaleFactor) noexcept
  {
    const auto toDevicePixels = [&](LayoutUnit distance)
    {
      return static_cast<float>(std::round(distance.ToDouble() * deviceScaleFactor) / deviceScaleFactor);
    };
    return {toDevicePixels(scrolled.Width()), toDevicePixels(scrolled.Height())};
  }

  SizeF LayerStickyOffset(LayoutSize stuckBy, LayoutSize scrolled, float deviceScaleFactor) noexcept
  {
    return LayerScrollOffset(stuckBy - scrolled, deviceScaleFactor)
           + LayerScrollOffset(scrolled, deviceScaleFactor);
  }

  SmallList<RoundedRect, 2> ClipsAroundLayer(Span<const FragmentOverflowClip> clips,
                                             const FragmentPaintScope &scope,
                                             float deviceScaleFactor) noexcept
  {
    SmallList<RoundedRect, 2> shapes;
    if (scope.Pieces->IsOutermost())
    {
      shapes.push_back(RoundedRect(SnapRectToDevicePixels(scope.Viewport, deviceScaleFactor)));
    }
    const auto add = [&](const FragmentOverflowClip &clip)
    {
      std::ranges::move(FragmentOverflowClipShapes(clip, deviceScaleFactor), std::back_inserter(shapes));
    };
    if (scope.LayerClips)
    {
      std::ranges::for_each(*scope.LayerClips, add);
    }
    std::ranges::for_each(clips, add);
    return shapes;
  }

  List<FragmentOverflowClip> FlowClipsOf(const layout::BoxFragment &fragment, LayoutPoint offset,
                                         const FragmentPaintScope &scope) noexcept
  {
    List<FragmentOverflowClip> clips;
    const auto it = scope.Scrollers->Clips.find(&fragment);
    if (it == scope.Scrollers->Clips.end())
    {
      return clips;
    }
    // Each has scrolled what's in it, the others too.
    auto scrolled = LayoutSize {};
    for (const auto &clip : it->second)
    {
      scrolled += FragmentScrollOffset(*clip.Fragment->GeneratingBox, scope);
    }
    for (const auto &clip : it->second)
    {
      clips.push_back(FragmentOverflowClipOf(*clip.Fragment, offset + clip.Distance + scrolled));
      scrolled -= FragmentScrollOffset(*clip.Fragment->GeneratingBox, scope);
    }
    return clips;
  }

  LayeredScrollerContent EnterLayeredScroller(const layout::BoxFragment &fragment, LayoutPoint offset,
                                              SmallList<RoundedRect, 2> around,
                                              const FragmentPaintScope &scope,
                                              float deviceScaleFactor) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    const auto scrolled = FragmentScrollOffset(box, scope);
    const auto clip = FragmentOverflowClipOf(fragment, offset);
    const auto clipRect = FragmentOverflowClipRect(clip);
    auto clips = krys::move(around);
    std::ranges::move(FragmentOverflowClipShapes(clip, deviceScaleFactor), std::back_inserter(clips));
    auto content = fragment.ScrollableOverflow;
    content.MoveBy(offset);
    content.Unite(clipRect);
    // Its edge may be within a pixel of the device.
    content.Expand(LayoutSize(1_lu, 1_lu));
    const auto scrolledBy = LayerScrollOffset(scrolled, deviceScaleFactor);
    const auto toContainer = AffineTransform().Translate(-static_cast<double>(scrolledBy.Width()),
                                                         -static_cast<double>(scrolledBy.Height()));
    auto &own = scope.Pieces->EnterScroller(box, clipRect, scrolledBy, SizeF(scope.View.Size()),
                                            {.ToContainer = TransformationMatrix(toContainer),
                                             .Contents = RectF(EnclosingRectI(content)),
                                             .Clips = krys::move(clips)});
    auto inIt = scope;
    inIt.Pieces = &scope.Pieces->OwnPieces();
    inIt.PiecesAround = inIt.Pieces;
    inIt.ScrolledByLayer = &fragment;
    // Its layer is what those clip.
    inIt.IsClippedOrTransformed = false;
    inIt.LayerClips = nullptr;
    inIt.LayerScroll = scrolled;
    inIt.Viewport.Move(LayoutSize(scrolledBy));
    inIt.ToBackdropRoot = scope.ToBackdropRoot * toContainer;
    return {own, inIt};
  }

  void PaintLayeredScroller(const layout::BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    auto around = ClipsAroundLayer(FlowClipsOf(fragment, offset, scope), scope, deviceScaleFactor);
    auto content = EnterLayeredScroller(fragment, offset, around, scope, deviceScaleFactor);
    PaintBlockContents(content.Context, fragment, offset, content.Scope, deviceScaleFactor);
    scope.Pieces->LeaveScroller();

    const auto &box = *fragment.GeneratingBox;
    const auto clipRect = FragmentOverflowClipRect(FragmentOverflowClipOf(fragment, offset));
    const auto borderBox = LayoutRect(offset, fragment.BorderBoxRect.Size());
    auto beside = Region(EnclosingRectI(borderBox));
    auto inside = EnclosingRectI(clipRect);
    if (LayoutRect(inside) != clipRect)
    {
      inside.Inflate(-1);
    }
    beside.Subtract(Region(inside));
    if (beside.IsEmpty())
    {
      return;
    }
    auto &scrollbars = scope.Pieces->EnterScrollbars(
      box, borderBox, {.Contents = RectF(beside.Bounds()), .Clips = krys::move(around)});
    PaintFragmentScrollbars(scrollbars, fragment, borderBox, scope);
    scope.Pieces->LeaveScroller();
  }
}
