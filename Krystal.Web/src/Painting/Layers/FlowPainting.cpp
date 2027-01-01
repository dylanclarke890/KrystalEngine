#include "Krystal.Web/Painting/Layers/FlowPainting.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Painting/Boxes/BoxDecorations.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Boxes/OutlinePainting.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/Text/LinePainting.hpp"

namespace krys::web::painting
{
  namespace
  {
    void PaintFloats(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                     const FragmentPaintScope &scope, float deviceScaleFactor,
                     const layout::Box *layer = nullptr) noexcept;
  }

  void PaintBlockContents(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                          const FragmentPaintScope &scope, float deviceScaleFactor,
                          const layout::Box *layer) noexcept
  {
    if (!layer && ScrollsOnLayer(context, fragment, scope))
    {
      PaintLayeredScroller(fragment, offset, scope, deviceScaleFactor);
      return;
    }
    PaintBlockDecorations(context, fragment, offset, scope, deviceScaleFactor, layer);
    PaintFloats(context, fragment, offset, scope, deviceScaleFactor, layer);
    PaintInlineContent(context, fragment, offset, scope, deviceScaleFactor, layer);
    PaintFlowOutlines(context, fragment, offset, scope, deviceScaleFactor, layer);
  }

  void PaintWholeFragment(GraphicsContext &context, const layout::BoxFragment &fragment,
                          const LayoutRect &borderBox, const FragmentPaintScope &scope,
                          float deviceScaleFactor) noexcept
  {
    auto isolates = IsolatesBlending(*fragment.GeneratingBox, scope);
    auto scopeInIt = scope;
    if (isolates)
    {
      context.BeginTransparencyLayer(1);
      scopeInIt.Pieces = nullptr;
    }
    PaintBoxDecorations(context, fragment, borderBox, scopeInIt, deviceScaleFactor);
    PaintBlockContents(context, fragment, borderBox.Location(), scopeInIt, deviceScaleFactor);
    PaintBoxOutline(context, fragment, borderBox, scope, deviceScaleFactor);
    if (isolates)
    {
      context.EndTransparencyLayer();
    }
  }

  namespace
  {
    /// @brief Paints each float under @p fragment, which is at @p offset, in tree order, each as a whole: its
    /// background and borders, then its contents.
    /// @see https://www.w3.org/TR/CSS2/zindex.html#painting-order
    void PaintFloats(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                     const FragmentPaintScope &scope, float deviceScaleFactor,
                     const layout::Box *layer) noexcept
    {
      GraphicsContextStateSaver clipSaver(context, false);
      if (!layer)
      {
        EnterFragmentFlow(context, clipSaver, fragment, offset, scope, deviceScaleFactor);
      }
      auto visible = LayoutRect(context.ClipBounds());
      visible.Inflate(scope.HighlightReach);
      for (const auto &child : layer ? Span<const layout::BoxFragment>(fragment.Children)
                                     : ChildrenPaintedIn(fragment, offset, visible, scope))
      {
        if (IsLayerFragment(child) || IsAtomicFragment(child) || child.GeneratingBox->IsRenderedLegend()
            || SkipsFlowChild(fragment, child, layer))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        if (IsPaintedOutside(child, borderBox.Location(), visible) && !HoldsLayeredScroller(child, scope))
        {
          continue;
        }
        if (!IsFloatFragment(child))
        {
          if (ScrollsOnLayer(context, child, scope))
          {
            continue;
          }
          PaintFloats(context, child, borderBox.Location(), scope, deviceScaleFactor);
          continue;
        }
        PaintWholeFragment(context, child, borderBox, scope, deviceScaleFactor);
      }
    }
  }

  void PaintLayerFlow(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                      const LayoutRect &borderBox, const FragmentPaintScope &scope,
                      float deviceScaleFactor) noexcept
  {
    // The viewport clips and scrolls the document too.
    auto clips =
      fragment.GeneratingBox->ClipsOverflow() || Is<layout::InitialContainingBlock>(*fragment.GeneratingBox);
    auto contentOffset = clips ? offset - FragmentScrollOffset(*fragment.GeneratingBox, scope) : offset;
    if (ScrollsOnLayer(context, fragment, scope))
    {
      PaintLayeredScroller(fragment, offset, scope, deviceScaleFactor);
    }
    else
    {
      GraphicsContextStateSaver clipStateSaver(context, clips);
      if (const auto clip = FragmentOverflowClipOf(fragment, borderBox.Location());
          clips && ClipsPainting(clip, scope))
      {
        ApplyFragmentOverflowClip(context, clip, deviceScaleFactor);
      }
      PaintBlockContents(context, fragment, contentOffset, scope, deviceScaleFactor);
    }
    PaintBoxOutline(context, fragment, borderBox, scope, deviceScaleFactor);
  }
}
