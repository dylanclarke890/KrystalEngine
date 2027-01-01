#include "Krystal.Web/Painting/Effects/BoxEffects.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/BoxLayout/Floats/BoxLayoutShape.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskLayer.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/BasicShape.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Boxes/BorderPainter.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/LinePainting.hpp"
#include "Krystal.Web/Painting/Text/SelectionPainting.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::painting
{
  FragmentClipReference FragmentClipReferenceOf(const layout::BoxFragment &fragment,
                                                const LayoutRect &borderBox,
                                                const layout::Box *inlineBox) noexcept
  {
    if (!inlineBox)
    {
      return {UnbrokenBorderBox(fragment, borderBox.Location()), fragment.Margin,
              FragmentBorderWidths(fragment.GeneratingBox->Style()),
              ContentInsetsOf(UnbrokenBoxOf(fragment))};
    }
    const auto &style = inlineBox->Style();
    for (const auto &line : fragment.Lines)
    {
      auto item =
        std::ranges::find(line.Items, inlineBox, [](const auto &entry) { return entry.GeneratingBox.get(); });
      if (item == line.Items.end())
      {
        continue;
      }
      auto zoom = style.UsedZoomForLength();
      auto basis = FragmentInlineSize(fragment);
      auto reference =
        FragmentClipReference {item->Rect,
                               {css::ToUsedKeywordsAsZero<LayoutUnit>(style.MarginTop(), basis, zoom),
                                css::ToUsedKeywordsAsZero<LayoutUnit>(style.MarginRight(), basis, zoom),
                                css::ToUsedKeywordsAsZero<LayoutUnit>(style.MarginBottom(), basis, zoom),
                                css::ToUsedKeywordsAsZero<LayoutUnit>(style.MarginLeft(), basis, zoom)},
                               FragmentBorderWidths(style),
                               InlineBoxPadding(style, fragment)};
      reference.BorderBox.MoveBy(borderBox.Location());
      reference.ContentInsets += reference.Border;
      // It doesn't have the sides that later pieces have.
      auto closedEdges = InlineFragmentClosedEdges(*item);
      for (auto side : AllBoxSides)
      {
        if (!closedEdges.At(side))
        {
          reference.Margin.SetAt(side, 0_lu);
          reference.Border.SetAt(side, 0_lu);
          reference.ContentInsets.SetAt(side, 0_lu);
        }
      }
      return reference;
    }
    return {};
  }

  const layout::SVGFragment *ApplyFragmentClipPath(GraphicsContext &context, const layout::Box &box,
                                                   const FragmentClipReference &reference,
                                                   const FragmentPaintScope &scope,
                                                   float deviceScaleFactor) noexcept
  {
    const auto &style = box.Style();
    const auto &clipPath = style.ClipPath();
    if (clipPath.IsReference())
    {
      const auto *effects = FragmentEffects(box, scope);
      auto [transform, userBox] = UserSpaceOf(style, reference.BorderBox, deviceScaleFactor);
      if (!effects || !effects->ClipPath || !HasSVGEffectIn(*effects->ClipPath, userBox))
      {
        return nullptr;
      }
      auto shape = SVGClipPathShape(*effects->ClipPath, userBox);
      if (!shape)
      {
        return effects->ClipPath;
      }
      shape->Path.Transform(transform);
      ClipToSVGShape(context, *shape);
      return nullptr;
    }
    if (auto shape = FragmentClipShapeOf(style, reference, deviceScaleFactor))
    {
      context.ClipPath(shape->Path, shape->WindRule);
    }
    return nullptr;
  }

  RoundedRect FragmentBackdropRect(const layout::BoxFragment &fragment, const LayoutRect &borderBox,
                                   float deviceScaleFactor) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    const auto &style = box.Style();
    auto rect = RoundedRect(SnapRectToDevicePixels(borderBox, deviceScaleFactor));
    if (HasClipProperty(box))
    {
      auto clipped = FragmentOverflowClipRect(FragmentClipPropertyOf(fragment, borderBox.Location()));
      clipped.Intersect(borderBox);
      rect = RoundedRect(SnapRectToDevicePixels(clipped, deviceScaleFactor));
    }
    else if (css::computed::HasBorderRadius(style))
    {
      rect = BorderShape::ShapeForBorderRect(style, borderBox)
               .DeprecatedRoundedRect()
               .PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    }
    return rect;
  }

  void PaintFragmentBackdrop(GraphicsContext &context, const layout::BoxFragment &fragment,
                             const LayoutRect &borderBox, const FragmentPaintScope &scope,
                             float deviceScaleFactor) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    const auto &style = box.Style();
    if (style.BackdropFilter().IsNone() || !scope.BackdropRoot || scope.BackdropStop || scope.Part)
    {
      return;
    }
    if (scope.PiecesAround && !(scope.Pieces && scope.Pieces->Records(context)))
    {
      // Otherwise it has been told already.
      scope.PiecesAround->AddBackdrop(box, null);
    }
    // FIXME: SVG filters.
    auto filters = css::ToFilterFunctions(style.BackdropFilter(), style);
    auto fromRoot = scope.ToBackdropRoot.Inverse();
    if (!filters || filters->empty() || !fromRoot || borderBox.IsEmpty())
    {
      return;
    }
    const auto rect = FragmentBackdropRect(fragment, borderBox, deviceScaleFactor);
    GraphicsContextStateSaver stateSaver(context);
    context.ClipRoundedRect(rect);
    // The first applies to what's painted, and so is innermost.
    for (const auto &filter : *filters | std::views::reverse)
    {
      context.SetLayerFilter(ToLayerFilter(filter, 1.f, FilterEdgeMode::Duplicate));
      context.BeginTransparencyLayer(1);
    }
    {
      GraphicsContextStateSaver rootStateSaver(context);
      // Only what's behind its box is filtered; its corners apply to the result.
      context.Clip(rect.Rect());
      context.ConcatTransform(*fromRoot);
      auto stop = FragmentBackdropStop {.Fragment = &fragment};
      scope.BackdropRoot->Paint(context, stop);
    }
    for (size_t index = 0; index < filters->size(); ++index)
    {
      context.EndTransparencyLayer();
    }
  }

  Maybe<layout::SVGClipShape> FragmentClipShapeOf(const css::ComputedStyle &style,
                                                  const FragmentClipReference &reference,
                                                  float deviceScaleFactor) noexcept
  {
    const auto &clipPath = style.ClipPath();
    if (auto basicShape = clipPath.TryBasicShape())
    {
      auto rect = reference.BorderBox;
      switch (basicShape->ReferenceBox())
      {
        case css::computed::GeometryBox::ContentBox:
        case css::computed::GeometryBox::FillBox:    Contract(rect, reference.ContentInsets); break;
        case css::computed::GeometryBox::PaddingBox: Contract(rect, reference.Border); break;
        case css::computed::GeometryBox::MarginBox:  Expand(rect, reference.Margin); break;
        default:                                     break;
      }
      auto snapped = SnapRectToDevicePixels(rect, deviceScaleFactor);
      return layout::SVGClipShape {
        css::ComputePath(basicShape->GetShape(), snapped, style.UsedZoomForLength()),
        css::ComputeWindRule(basicShape->GetShape())};
    }
    if (auto clipBox = clipPath.TryBox())
    {
      auto rounded = ComputeRoundedRectForBoxShape(clipBox->ReferenceBox(), style, reference.BorderBox,
                                                   reference.Margin, reference.ContentInsets)
                       .PixelSnappedRoundedRectForPainting(deviceScaleFactor);
      auto shape = layout::SVGClipShape {};
      shape.Path.AddRoundedRect(rounded);
      return shape;
    }
    return null;
  }

  FragmentFilter FragmentFilterOf(const layout::Box &box, const LayoutRect &borderBox,
                                  const LayoutRect &bounds, const FragmentPaintScope &scope,
                                  float deviceScaleFactor) noexcept
  {
    const auto &style = box.Style();
    auto filter = FragmentFilter {.Box = {.Style = &style,
                                          .Effects = FragmentEffects(box, scope),
                                          .Zoom = style.UsedZoomForLength().Value}};
    if (style.Filter().HasReferenceFilter())
    {
      auto [transform, userBox] = UserSpaceOf(style, borderBox, deviceScaleFactor);
      filter.Transform = transform;
      filter.Bounds = RectF(EnclosingRectI(RectF(bounds)));
      filter.Bounds.Scale(1 / style.UsedZoom());
      filter.Box.Viewport = userBox.Size();
      filter.Box.Zoom = 1;
    }
    else
    {
      auto painted = bounds;
      painted.MoveBy(borderBox.Location());
      filter.Bounds = RectF(EnclosingRectI(RectF(painted)));
    }
    filter.Box.BoundingBox = filter.Bounds;
    return filter;
  }

  bool IsFragmentMasked(const css::ComputedStyle &style, const layout::SVGEffects *effects,
                        const LayoutRect &borderBox) noexcept
  {
    return HasFragmentMask(style)
           && (!effects || effects->Masks.empty() || style.MaskBorderSource().TryStyleImage()
               || std::ranges::any_of(effects->Masks, [&](const layout::SVGFragment *mask)
                                      { return !mask || HasSVGEffectIn(*mask, RectF(borderBox)); }));
  }

  void PaintFragmentMask(GraphicsContext &context, const PositionedFragment &positioned,
                         const LayoutRect &borderBox, const FragmentPaintScope &scope,
                         float deviceScaleFactor) noexcept
  {
    const auto &fragment = *positioned.Fragment;
    const auto &box = positioned.InlineBox ? *positioned.InlineBox : *fragment.GeneratingBox;
    const auto &style = box.Style();
    auto area = FragmentBackgroundArea {};
    area.LayersStyle = &style;
    area.BoxStyle = &style;
    area.IsMask = true;
    area.Effects = FragmentEffects(box, scope);
    auto paintLayers = [&](const LayoutRect &rect)
    {
      area.Rect = rect;
      area.ImageRect = rect;
      PaintFragmentBackground(context, area, scope, deviceScaleFactor);
    };
    GraphicsContextStateSaver stateSaver(context);
    context.SetCompositeOperation(CompositeOperator::DestinationIn);
    context.BeginTransparencyLayer(1);
    context.SetCompositeOperation(CompositeOperator::SourceOver);
    GraphicsContextStateSaver partStateSaver(context);
    if (positioned.InlineBox)
    {
      // A block's piece has none of its sides.
      area.ClosedEdges = RectEdges<bool> {false};
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox.get() != positioned.InlineBox)
          {
            continue;
          }
          auto itemRect = line.HeldBlock ? line.LineBoxRect : item.Rect;
          itemRect.MoveBy(borderBox.Location());
          if (line.HeldBlock)
          {
            paintLayers(itemRect);
            continue;
          }
          PaintInlineBoxBackground(context, fragment, borderBox.Location(), item, itemRect, scope,
                                   deviceScaleFactor, false, true);
          if (item.IsFirstForBox && item.IsLastForBox)
          {
            BorderPainter(context, deviceScaleFactor)
              .PaintNinePieceImage(itemRect, style, style.MaskBorder(), CompositeOperator::SourceOver);
          }
          else if (style.MaskBorderSource().TryStyleImage())
          {
            PaintInlineNinePieceStrip(context, fragment, item, itemRect, style.MaskBorder(),
                                      deviceScaleFactor, false);
          }
        }
      }
    }
    else
    {
      area.Border = FragmentBorderWidths(style);
      area.Padding = FragmentPadding(fragment, area.Border);
      auto masked = UnbrokenBorderBox(fragment, borderBox.Location());
      ClipToFragmentPart(context, fragment, borderBox, deviceScaleFactor);
      paintLayers(masked);
      BorderPainter(context, deviceScaleFactor)
        .PaintNinePieceImage(masked, style, style.MaskBorder(), CompositeOperator::SourceOver);
    }
    partStateSaver.Restore();
    context.EndTransparencyLayer();
  }

  void PaintSVGMaskLayers(GraphicsContext &context, const layout::SVGFragment &fragment,
                          const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    const auto &style = fragment.GeneratingBox->Style();
    auto objectBoundingBox = SVGEffectBoxOf(fragment);
    auto boxFor = [&](css::computed::FillBox box)
    {
      switch (box)
      {
        case css::computed::FillBox::BorderBox:
        case css::computed::FillBox::StrokeBox: return LayoutRect(SVGEffectStrokeBoxOf(fragment));
        case css::computed::FillBox::ViewBox:   return LayoutRect(RectF({}, fragment.NearestViewport));
        case css::computed::FillBox::NoClip:    return LayoutRect(context.ClipBounds());
        default:                                return LayoutRect(objectBoundingBox);
      }
    };
    GraphicsContextStateSaver stateSaver(context);
    context.SetCompositeOperation(CompositeOperator::DestinationIn);
    context.BeginTransparencyLayer(1);
    context.SetCompositeOperation(CompositeOperator::SourceOver);
    PaintMaskLayers(
      context, style.MaskLayers(), fragment.References ? &fragment.References->Effects : nullptr,
      [&](const css::computed::MaskLayer &layer, const layout::SVGFragment *mask,
          CompositeOperator compositeOperator)
      {
        if (mask)
        {
          if (HasSVGEffectIn(*mask, objectBoundingBox))
          {
            PaintSVGMask(context, *mask, objectBoundingBox, layer.GetMaskMode(), compositeOperator, scope,
                         deviceScaleFactor);
          }
          return;
        }
        // `border-box` is its stroke box to clip to, but its fill box to position images in.
        auto origin = layer.GetOrigin();
        auto area = FragmentBackgroundArea {};
        area.LayersStyle = &style;
        area.BoxStyle = &style;
        area.PositioningBox =
          boxFor(origin == css::computed::FillBox::BorderBox ? css::computed::FillBox::FillBox : origin);
        area.Rect = boxFor(layer.GetClip());
        area.ImageRect = area.Rect;
        area.ImageRect.Unite(*area.PositioningBox);
        // None of them are snapped to pixels.
        PaintFragmentBackgroundLayer(context, area, layer, false, Colour(), scope,
                                     static_cast<float>(FixedPointDenominator), compositeOperator);
      });
    context.EndTransparencyLayer();
  }
}
