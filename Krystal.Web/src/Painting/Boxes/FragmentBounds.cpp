#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Borders/Used/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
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
#include "Krystal.Web/Painting/Boxes/BoxDecorations.hpp"
#include "Krystal.Web/Painting/Effects/BoxEffects.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/StackingContexts.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"
#include "Krystal.Web/Rendering/Painting/BorderEdge.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/Painting/StyledMarkedText.hpp"
#include "Krystal.Web/Rendering/Shapes/BoxLayoutShape.hpp"
#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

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
    /// @p offset, paint, or those in the inline box @p layer on it, but for those in layers in it.
    KRYS_NODISCARD LayoutRect FragmentLineInlineBounds(const layout::BoxFragment &fragment,
                                                       const layout::LineFragment &line, LayoutPoint offset,
                                                       const layout::Box *layer) noexcept
    {
      auto bounds = LayoutRect {};
      for (const auto &item : line.Items)
      {
        const auto &itemBox = *item.GeneratingBox;
        auto isText = Is<layout::InlineTextBox>(itemBox);
        if ((!isText && !itemBox.IsInlineBox()) || (layer && !IsInInlineBox(itemBox, *layer))
            || OutermostLayerInlineBox(itemBox, *fragment.GeneratingBox, layer))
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
      auto bounds = FragmentDecorationBounds(
        style, fragment.DecorationRect ? fromBorderBox(*fragment.DecorationRect) : borderBox);
      auto flow = FragmentFlowBounds(fragment, offset, scope, deviceScaleFactor);
      if (style.OutlineStyle() == css::computed::OutlineStyle::Auto)
      {
        // It's around its content too.
        flow = FragmentDecorationBounds(style, flow);
      }
      bounds.Unite(flow);
      for (const auto &line : fragment.CollapsedBorders)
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

  namespace
  {
    /// @brief A rectangle around what PaintPositionedFragment() paints of @p positioned.
    KRYS_NODISCARD LayoutRect PositionedFragmentBounds(const PositionedFragment &positioned,
                                                       const FragmentPaintScope &scope,
                                                       float deviceScaleFactor) noexcept
    {
      const auto &fragment = *positioned.Fragment;
      const auto &box = positioned.InlineBox ? *positioned.InlineBox : *fragment.GeneratingBox;
      auto borderBox = positioned.BorderBox;
      auto transform = EnterFragmentTransform(positioned, borderBox, scope, deviceScaleFactor);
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
      if (transform)
      {
        bounds = EnclosingLayoutRect(transform->MapRect(RectF(bounds)));
      }
      for (const auto &clip : positioned.Clips)
      {
        bounds.Intersect(FragmentOverflowClipRect(clip));
      }
      return bounds;
    }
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
      for (const auto &layer : StackingContextLayers(fragment, borderBox.Location(), scope, inlineBox))
      {
        bounds.Unite(PositionedFragmentBounds(layer, scope, deviceScaleFactor));
      }
    }
    return bounds;
  }
}
