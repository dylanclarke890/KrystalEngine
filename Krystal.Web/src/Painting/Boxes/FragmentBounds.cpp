#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/BoxLayout/Floats/BoxLayoutShape.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Borders/Used/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/CSS/UI/Used/Outline.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/Boxes/BoxDecorations.hpp"
#include "Krystal.Web/Painting/Effects/BoxEffects.hpp"
#include "Krystal.Web/Painting/Effects/MotionPath.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/ScrollerLayers.hpp"
#include "Krystal.Web/Painting/Layers/StackingContexts.hpp"
#include "Krystal.Web/Painting/Math/MathPainter.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <utility>

namespace krys::web::painting
{
  namespace
  {
    /// @brief A rectangle around the border box @p borderBox of a box with @p style, and the shadows, border
    /// image and outline it has around it.
    KRYS_NODISCARD LayoutRect FragmentDecorationBounds(const css::ComputedStyle &style,
                                                       const LayoutRect &borderBox) noexcept
    {
      auto bounds = borderBox;
      auto unite = [&](const RectEdges<LayoutUnit> &outsets)
      {
        auto rect = borderBox;
        Expand(rect, outsets);
        bounds.Unite(rect);
      };
      if (!style.BoxShadow().IsNone())
      {
        // By how far its edges move, so what's past the left and top is negative.
        auto extent = css::computed::ShadowOutsetExtent(style.BoxShadow(), style.UsedZoomForLength());
        extent.Top() = -extent.Top();
        extent.Left() = -extent.Left();
        unite(extent);
      }
      if (css::computed::HasBorderImageOutsets(style))
      {
        unite(css::used::BorderImageOutsets(style));
      }
      if (css::used::HasOutlineInVisualOverflow(style))
      {
        unite(RectEdges<LayoutUnit> {LayoutUnit(css::used::OutlineSize(style))});
      }
      return bounds;
    }

    /// @brief A rectangle around all of @p item, text, and its emphasis marks.
    KRYS_NODISCARD LayoutRect FragmentTextBounds(const layout::InlineFragment &item) noexcept
    {
      const auto &style = item.Style();
      auto bounds = item.InkOverflow;
      auto isAbove = FragmentEmphasisMarkIsAbove(style);
      auto mark = isAbove ? style.TextEmphasisStyle().MarkString() : StringAtom {};
      if (mark.View().empty())
      {
        return bounds;
      }
      auto height = LayoutUnit::FromFloatCeil(style.GetFontCascade().FloatEmphasisMarkHeight(mark));
      auto marks = RectEdges<LayoutUnit> {};
      if (auto writingMode = style.GetWritingMode(); writingMode.IsHorizontal())
      {
        (*isAbove ? marks.Top() : marks.Bottom()) = height;
      }
      else
      {
        (*isAbove == writingMode.IsLineOverRight() ? marks.Right() : marks.Left()) = height;
      }
      auto marked = item.Rect;
      Expand(marked, marks);
      bounds.Unite(marked);
      return bounds;
    }

    /// @brief A rectangle around what the inline boxes and text on @p line of @p fragment, which is at
    /// @p offset, paint, or those in the inline box @p layer on it, but for those in layers in it. If it's
    /// given, @p hasLayers is set to true if any are, or anything else on the line is.
    KRYS_NODISCARD LayoutRect FragmentLineInlineBounds(const layout::BoxFragment &fragment,
                                                       const layout::LineFragment &line, LayoutPoint offset,
                                                       const layout::Box *layer,
                                                       bool *hasLayers = nullptr) noexcept
    {
      auto bounds = LayoutRect {};
      // What's next to each other on a line is mostly in the same box.
      const layout::Box *lastParent = nullptr;
      auto lastIsInLayer = false;
      for (const auto &item : line.Items)
      {
        const auto &itemBox = *item.GeneratingBox;
        auto isText = Is<layout::InlineTextBox>(itemBox);
        auto isInline = isText || itemBox.IsInlineBox();
        if ((!isInline && !hasLayers) || (layer && !IsInInlineBox(itemBox, *layer)))
        {
          continue;
        }
        auto isInLayer = false;
        if (isText && lastParent == &itemBox.Parent())
        {
          isInLayer = lastIsInLayer;
        }
        else
        {
          isInLayer = OutermostLayerInlineBox(itemBox, *fragment.GeneratingBox, layer) != nullptr;
          if (isText)
          {
            lastParent = &itemBox.Parent();
            lastIsInLayer = isInLayer;
          }
        }
        if (hasLayers && isInLayer)
        {
          *hasLayers = true;
        }
        if (!isInline || isInLayer)
        {
          continue;
        }
        bounds.Unite(isText ? FragmentTextBounds(item) : FragmentDecorationBounds(item.Style(), item.Rect));
      }
      if (line.EllipsisRect && !layer)
      {
        bounds.Unite(*line.EllipsisRect);
      }
      if (!bounds.IsEmpty())
      {
        bounds.MoveBy(offset);
      }
      return bounds;
    }

    KRYS_NODISCARD LayoutRect FragmentFlowBounds(const layout::BoxFragment &fragment, LayoutPoint offset,
                                                 const FragmentPaintScope &scope, float deviceScaleFactor,
                                                 const layout::Box *layer = nullptr) noexcept;

    /// @brief A rectangle around what @p fragment, whose border box is @p borderBox, and its flow paint.
    KRYS_NODISCARD LayoutRect FragmentBounds(const layout::BoxFragment &fragment, const LayoutRect &borderBox,
                                             const FragmentPaintScope &scope,
                                             float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      auto offset = borderBox.Location();
      auto fromBorderBox = [&](LayoutRect rect)
      {
        rect.MoveBy(offset);
        return rect;
      };
      auto bounds = FragmentDecorationBounds(style, fragment.RareData().DecorationRect
                                                      ? fromBorderBox(*fragment.RareData().DecorationRect)
                                                      : borderBox);
      auto flow = FragmentFlowBounds(fragment, offset, scope, deviceScaleFactor);
      if (style.OutlineStyle() == css::computed::OutlineStyle::Auto)
      {
        // It's around its content too.
        flow = FragmentDecorationBounds(style, flow);
      }
      bounds.Unite(flow);
      for (const auto &line : fragment.RareData().CollapsedBorders)
      {
        bounds.Unite(fromBorderBox(line.Rect));
      }
      if (fragment.SVG)
      {
        bounds.Unite(SVGPaintedBounds(*fragment.SVG, borderBox, fromBorderBox(fragment.ContentBoxRect), scope,
                                      deviceScaleFactor));
      }
      return bounds;
    }

    /// @brief A rectangle around what's painted of the flow under @p fragment, which is at @p offset, or of
    /// what's in the inline box @p layer on its lines, but for the layers in it.
    LayoutRect FragmentFlowBounds(const layout::BoxFragment &fragment, LayoutPoint offset,
                                  const FragmentPaintScope &scope, float deviceScaleFactor,
                                  const layout::Box *layer) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      auto bounds = LayoutRect {};
      auto clip = layer ? Maybe<LayoutRect> {} : FragmentControlClip(fragment, offset, scope);
      if (!layer && box.ClipsOverflow())
      {
        auto overflowClip = FragmentOverflowClipRect(FragmentOverflowClipOf(fragment, offset));
        clip = clip ? Intersection(*clip, overflowClip) : overflowClip;
        offset -= FragmentScrollOffset(box, scope);
      }
      for (const auto &line : fragment.Lines)
      {
        bounds.Unite(FragmentLineInlineBounds(fragment, line, offset, layer));
      }
      if (!layer)
      {
        for (const auto &rule : FragmentColumnRules(fragment, offset))
        {
          bounds.Unite(rule);
        }
      }
      auto legend = LayoutRect {};
      for (const auto &child : fragment.Children)
      {
        if (IsLayerFragment(child) || SkipsFlowChild(fragment, child, layer))
        {
          continue;
        }
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        (child.GeneratingBox->IsRenderedLegend() ? legend : bounds)
          .Unite(FragmentBounds(child, borderBox, scope, deviceScaleFactor));
      }
      if (clip)
      {
        bounds.Intersect(*clip);
      }
      bounds.Unite(legend);
      return bounds;
    }
  }

  LayoutRect FilteredBorderBox(const PositionedFragment &positioned, const LayoutRect &borderBox) noexcept
  {
    return positioned.InlineBox
             ? FragmentClipReferenceOf(*positioned.Fragment, borderBox, positioned.InlineBox).BorderBox
             : borderBox;
  }

  LayoutRect PositionedContentBounds(const PositionedFragment &positioned, const LayoutRect &borderBox,
                                     const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    const auto &fragment = *positioned.Fragment;
    const auto &box = positioned.InlineBox ? *positioned.InlineBox : *fragment.GeneratingBox;
    auto bounds = LayoutRect {};
    if (box.Style().Filter().IsNone())
    {
      bounds = FragmentLayerBounds(positioned, borderBox, scope, deviceScaleFactor);
    }
    else
    {
      auto reference = FilteredBorderBox(positioned, borderBox);
      auto fromReference = borderBox;
      fromReference.MoveBy(-reference.Location());
      bounds = FragmentLayerBounds(positioned, fromReference, scope, deviceScaleFactor);
      auto filter = FragmentFilterOf(box, reference, bounds, scope, deviceScaleFactor);
      bounds.MoveBy(reference.Location());
      switch (FilterEffectOn(filter.Box))
      {
        case layout::FilterEffect::None: break;
        case layout::FilterEffect::Filters:
          bounds = EnclosingLayoutRect(filter.Transform.MapRect(FilteredBounds(filter.Box, filter.Bounds)));
          break;
        case layout::FilterEffect::Hides: return {};
      }
    }
    if (!positioned.InlineBox && HasClipProperty(box))
    {
      bounds.Intersect(FragmentOverflowClipRect(FragmentClipPropertyOf(fragment, borderBox.Location())));
    }
    return bounds;
  }

  namespace
  {
    /// @brief The bounds of where @p matrix has @p rect: as good as everywhere if some of it's behind the
    /// viewer, as what isn't goes on for ever.
    KRYS_NODISCARD LayoutRect BoundsInPerspective(const TransformationMatrix &matrix,
                                                  const RectF &rect) noexcept
    {
      constexpr auto Nearest = 1e-3;
      const auto isInFront = [&](float x, float y)
      {
        return matrix.M14() * x + matrix.M24() * y + matrix.M44() > Nearest;
      };
      if (isInFront(rect.X(), rect.Y()) && isInFront(rect.MaxX(), rect.Y())
          && isInFront(rect.X(), rect.MaxY()) && isInFront(rect.MaxX(), rect.MaxY()))
      {
        return EnclosingLayoutRect(matrix.MapRect(rect));
      }
      constexpr auto Far = 1'000'000;
      return LayoutRect(-Far, -Far, 2 * Far, 2 * Far);
    }
  }

  LayoutRect PositionedFragmentBounds(const PositionedFragment &positioned, const FragmentPaintScope &scope,
                                      float deviceScaleFactor) noexcept
  {
    auto borderBox = positioned.BorderBox;
    auto transform = EnterFragmentTransform(positioned, borderBox, scope, deviceScaleFactor);
    const auto ownBounds = PositionedContentBounds(positioned, borderBox, scope, deviceScaleFactor);
    auto bounds = ownBounds;
    if (transform)
    {
      bounds = EnclosingLayoutRect(transform->MapRect(RectF(ownBounds)));
    }
    auto borderBoxIn3D = positioned.BorderBox;
    const auto in3D = EnterFragmentTransform3D(positioned, borderBoxIn3D, scope, deviceScaleFactor);
    if (in3D && in3D->HasPerspective())
    {
      // Without a layer it's painted flat.
      bounds.Unite(BoundsInPerspective(*in3D, RectF(ownBounds)));
    }
    for (const auto &clip : positioned.Clips)
    {
      bounds.Intersect(FragmentOverflowClipRect(clip));
    }
    return bounds;
  }

  LayoutRect FragmentLayerBounds(const PositionedFragment &positioned, const LayoutRect &borderBox,
                                 const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    const auto &fragment = *positioned.Fragment;
    const auto *inlineBox = positioned.InlineBox;
    auto bounds = inlineBox
                    ? FragmentFlowBounds(fragment, borderBox.Location(), scope, deviceScaleFactor, inlineBox)
                    : FragmentBounds(fragment, borderBox, scope, deviceScaleFactor);
    if (EstablishesStackingContext(inlineBox ? *inlineBox : *fragment.GeneratingBox))
    {
      List<PositionedFragment> found;
      for (const auto &layer : PaintedLayersOf(fragment, borderBox.Location(), scope, inlineBox, found))
      {
        bounds.Unite(PositionedFragmentBounds(layer, scope, deviceScaleFactor));
      }
    }
    return bounds;
  }

  namespace
  {
    /// @brief How far past its own edges what the theme draws of a control, or a marker, may go.
    constexpr auto DrawnPastEdges = 8_lu;

    /// @brief Finds the bounds of @p line, whose text and inline boxes paint in @p bounds, unless there's
    /// more than those on it.
    void RecordLinePaintedBounds(layout::LineFragment &line, LayoutRect bounds) noexcept
    {
      line.PaintedBounds = null;
      if (line.HeldBlock
          || std::ranges::any_of(line.Items,
                                 [](const layout::InlineFragment &item)
                                 {
                                   return !Is<layout::InlineTextBox>(*item.GeneratingBox)
                                          && !item.GeneratingBox->IsInlineBox()
                                          && !item.GeneratingBox->IsLineBreakBox();
                                 }))
      {
        return;
      }
      // The selection and highlights fill the line, and carets stand at its ends.
      bounds.Unite(line.LineBoxRect);
      bounds.Unite(line.RootInlineBoxRect);
      bounds.Inflate(DrawnPastEdges);
      line.PaintedBounds = bounds;
    }
  }

  namespace
  {
    /// @brief Whether @p box is an outermost `<svg>`'s, whose fragment is only given its content once the
    /// page is laid out.
    KRYS_NODISCARD bool HasSVGContent(const layout::Box &box) noexcept
    {
      const auto *element = DynamicDowncast<layout::ElementBox>(box);
      return element && element->ReplacedContent();
    }
  }

  void RecordPaintedBounds(layout::BoxFragment &fragment,
                           const HashSet<const layout::Box *> &restyled) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    const auto isRestyled = restyled.contains(&box);
    if (fragment.HasPaintedBounds && !isRestyled)
    {
      return;
    }
    fragment.HasPaintedBounds = true;
    const auto &style = box.Style();
    auto flow = LayoutRect {};
    auto isKnown = true;
    auto holdsOnlyFlow = true;
    auto holdsLayers = false;
    auto isInFlow = [&](const layout::Box &inFragment)
    {
      return !OutermostLayerInlineBox(inFragment, box, nullptr);
    };
    auto unite = [&](const Maybe<LayoutRect> &bounds, LayoutPoint offset)
    {
      isKnown = isKnown && bounds;
      if (bounds)
      {
        auto moved = *bounds;
        moved.MoveBy(offset);
        flow.Unite(moved);
      }
    };
    // What's known already isn't changed, as it may be shared.
    const auto isLineKnown = [&](const layout::LineFragment &line)
    {
      return line.PaintedBounds && !isRestyled;
    };
    for (const auto &line : fragment.Lines.Items())
    {
      if (isLineKnown(line))
      {
        // It was found before its block was sized or moved.
        holdsOnlyFlow = holdsOnlyFlow && !line.HoldsLayers;
        holdsLayers = holdsLayers || line.HoldsLayers;
        flow.Unite(*line.PaintedBounds);
      }
    }
    const auto areLinesKnown = std::ranges::all_of(fragment.Lines.Items(), isLineKnown);
    for (auto &line :
         areLinesKnown ? Span<layout::LineFragment> {} : Span<layout::LineFragment>(fragment.Lines))
    {
      if (isLineKnown(line))
      {
        continue;
      }
      auto hasLayers = false;
      const auto inlineBounds = FragmentLineInlineBounds(fragment, line, {}, nullptr, &hasLayers);
      RecordLinePaintedBounds(line, inlineBounds);
      line.HoldsLayers = hasLayers;
      holdsOnlyFlow = holdsOnlyFlow && !hasLayers;
      holdsLayers = holdsLayers || hasLayers;
      // What makes a line's unknown is among the children too.
      flow.Unite(line.PaintedBounds.value_or(line.LineBoxRect));
      flow.Unite(inlineBounds);
    }
    for (const auto &rule : FragmentColumnRules(fragment, {}))
    {
      flow.Unite(rule);
    }
    fragment.ChildrenPaintedBounds.clear();
    const auto groups = fragment.Children.size() > 2 * layout::BoxFragment::ChildrenPerBounds;
    size_t index = 0;
    if (std::ranges::any_of(
          fragment.Children.Items(), [&](const layout::BoxFragment &child)
          { return !child.HasPaintedBounds || restyled.contains(child.GeneratingBox.get()); }))
    {
      for (auto &child : fragment.Children)
      {
        RecordPaintedBounds(child, restyled);
      }
    }
    for (const auto &child : fragment.Children.Items())
    {
      if (groups)
      {
        if (index++ % layout::BoxFragment::ChildrenPerBounds == 0)
        {
          fragment.ChildrenPaintedBounds.emplace_back(LayoutRect {});
        }
        if (auto &group = fragment.ChildrenPaintedBounds.back(); group && !IsLayerFragment(child))
        {
          if (child.PaintedBounds)
          {
            auto bounds = *child.PaintedBounds;
            bounds.MoveBy(child.BorderBoxRect.Location());
            group->Unite(bounds);
          }
          else
          {
            group = null;
          }
        }
      }
      const auto &childBox = *child.GeneratingBox;
      const auto isLayer = IsLayerFragment(child);
      const auto isLayerOrInOne =
        isLayer || !isInFlow(childBox) || MotionPath::NeedsContainingBlock(childBox.Style().OffsetPath());
      holdsOnlyFlow = holdsOnlyFlow && child.HoldsOnlyFlow && !HasSVGContent(childBox) && !isLayerOrInOne;
      holdsLayers = holdsLayers || child.HoldsLayers || isLayerOrInOne;
      if (!isLayer && !SkipsFlowChild(fragment, child, nullptr))
      {
        unite(child.PaintedBounds, child.BorderBoxRect.Location());
      }
    }
    fragment.HoldsOnlyFlow = holdsOnlyFlow;
    fragment.HoldsLayers = holdsLayers;
    // However it's scrolled, nothing shows past its clip; a fieldset's legend isn't in that.
    if (box.ClipsOverflow() && !fragment.RareData().LegendGap)
    {
      flow = FragmentOverflowClipRect(FragmentOverflowClipOf(fragment, {}));
      isKnown = true;
    }
    // An `<svg>` that doesn't clip can paint anywhere.
    auto clipsSVG = css::computed::IsNonVisibleOverflow(style.OverflowX())
                    && css::computed::IsNonVisibleOverflow(style.OverflowY());
    if (!isKnown || (HasSVGContent(box) && !clipsSVG))
    {
      fragment.PaintedBounds = null;
      return;
    }
    auto borderBox = LayoutRect({}, fragment.BorderBoxRect.Size());
    auto bounds = FragmentDecorationBounds(style, fragment.RareData().DecorationRect.value_or(borderBox));
    if (style.OutlineStyle() == css::computed::OutlineStyle::Auto)
    {
      flow = FragmentDecorationBounds(style, flow);
    }
    bounds.Unite(borderBox);
    bounds.Unite(flow);
    if (const auto &math = fragment.RareData().Math)
    {
      bounds.Unite(MathDrawingBounds(style, math->Drawing));
    }
    for (const auto &line : fragment.RareData().CollapsedBorders)
    {
      bounds.Unite(line.Rect);
    }
    auto isMarker = box.IsListMarkerBox();
    bounds.Inflate(isMarker ? DrawnPastEdges + LayoutUnit(style.GetFontCascade().Size()) : DrawnPastEdges);
    fragment.PaintedBounds = bounds;
  }

  namespace
  {
    KRYS_NODISCARD bool AreBoundsOutside(const Maybe<LayoutRect> &bounds, LayoutPoint offset,
                                         const LayoutRect &visible) noexcept
    {
      if (!bounds)
      {
        return false;
      }
      auto moved = *bounds;
      moved.MoveBy(offset);
      return !moved.Intersects(visible);
    }
  }

  bool IsPaintedOutside(const layout::BoxFragment &fragment, LayoutPoint location,
                        const LayoutRect &visible) noexcept
  {
    return AreBoundsOutside(fragment.PaintedBounds, location, visible);
  }

  Span<const layout::BoxFragment> ChildrenPaintedIn(const layout::BoxFragment &fragment, LayoutPoint offset,
                                                    const LayoutRect &visible,
                                                    const FragmentPaintScope &scope) noexcept
  {
    const auto all = Span<const layout::BoxFragment>(fragment.Children);
    const auto &groups = fragment.ChildrenPaintedBounds;
    if (groups.empty() || (scope.Scrollers && scope.Scrollers->Parents.contains(&fragment)))
    {
      return all;
    }
    size_t first = 0;
    auto last = groups.size();
    while (first < last && AreBoundsOutside(groups[first], offset, visible))
    {
      ++first;
    }
    while (last > first && AreBoundsOutside(groups[last - 1], offset, visible))
    {
      --last;
    }
    if (first == last)
    {
      return {};
    }
    const auto start = first * layout::BoxFragment::ChildrenPerBounds;
    return all.subspan(start, std::min(last * layout::BoxFragment::ChildrenPerBounds, all.size()) - start);
  }

  bool IsPaintedOutside(const layout::LineFragment &line, LayoutPoint offset,
                        const LayoutRect &visible) noexcept
  {
    return AreBoundsOutside(line.PaintedBounds, offset, visible);
  }

  bool MayPaintIn(const layout::BoxFragment &fragment, const layout::LineFragment &line, LayoutPoint location,
                  const LayoutRect &rect) noexcept
  {
    return !IsPaintedOutside(line, location, rect)
           && FragmentLineInlineBounds(fragment, line, location, nullptr).Intersects(rect);
  }

  bool MayPaintIn(const layout::BoxFragment &fragment, LayoutPoint location, const LayoutRect &rect) noexcept
  {
    if (IsLayerFragment(fragment) || IsPaintedOutside(fragment, location, rect))
    {
      return false;
    }
    const auto &box = *fragment.GeneratingBox;
    const auto &style = box.Style();
    if (fragment.RareData().Math || fragment.SVG || box.IsListMarkerBox()
        || !fragment.RareData().CollapsedBorders.empty())
    {
      return true;
    }
    auto decorations =
      fragment.RareData().DecorationRect.value_or(LayoutRect({}, fragment.BorderBoxRect.Size()));
    decorations.MoveBy(location);
    if (css::computed::IsNativeAppearance(style.UsedAppearance()))
    {
      decorations.Inflate(DrawnPastEdges);
    }
    // Anything else has nothing of its own to show.
    const auto isShown = box.IsReplacedBox() || css::computed::IsNativeAppearance(style.UsedAppearance())
                         || HasFragmentBackground(style) || css::computed::HasVisibleBorder(style)
                         || !style.BoxShadow().IsNone() || css::computed::HasOutline(style)
                         || box.ClipsOverflow() || !fragment.RareData().ColumnSets.empty();
    if (isShown && FragmentDecorationBounds(style, decorations).Intersects(rect))
    {
      return true;
    }
    // What a scroll container has in it is in that.
    return !box.ClipsOverflow()
           && (std::ranges::any_of(fragment.Lines, [&](const layout::LineFragment &line)
                                   { return MayPaintIn(fragment, line, location, rect); })
               || std::ranges::any_of(
                 fragment.Children,
                 [&](const layout::BoxFragment &child)
                 {
                   return MayPaintIn(child, location + ToLayoutSize(child.BorderBoxRect.Location()), rect);
                 }));
  }

  bool MayPaintAfter(const layout::LineFragment &line, const layout::InlineFragment &item, LayoutPoint offset,
                     const LayoutRect &rect) noexcept
  {
    if (item.IsFullyTruncated || line.EllipsisRect)
    {
      return true;
    }
    auto isAfter = false;
    for (const auto &other : line.Items)
    {
      const auto &box = *other.GeneratingBox;
      if (box.IsInlineBox() && css::computed::HasOutline(other.Style()))
      {
        // Outlines are over all of it.
        return true;
      }
      if (std::exchange(isAfter, isAfter || &other == &item) && !box.IsAtomicInlineBox())
      {
        auto bounds = box.IsInlineBox() ? FragmentDecorationBounds(other.Style(), other.Rect) : other.Rect;
        bounds.Unite(other.InkOverflow);
        bounds.MoveBy(offset);
        if (bounds.Intersects(rect))
        {
          return true;
        }
      }
    }
    return false;
  }
}
