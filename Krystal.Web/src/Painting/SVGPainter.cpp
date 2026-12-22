#include "Krystal.Web/Painting/SVGPainter.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Graphics/Pattern.hpp"
#include "Krystal.Web/Layout/FormattingContexts/SVG/SVGLayout.hpp"
#include "Krystal.Web/Layout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/Layout/Fragments/SVGResource.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/Rendering/Painting/OutlinePainter.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"

namespace krys::web::painting
{
  namespace
  {
    using layout::SVGFragment;
    using layout::SVGFragmentType;
    using layout::SVGShapeType;

    /// @brief A gradient, and what takes its space to the one it's painted in.
    struct SVGGradientBrush
    {
      Ref<web::Gradient> Gradient;
      AffineTransform Transform;
    };

    /// @brief What a shape is filled or stroked with.
    using SVGBrush = Variant<Colour, SVGGradientBrush, Ref<Pattern>>;

    KRYS_NODISCARD bool IsSVGFragmentVisible(const SVGFragment &fragment) noexcept
    {
      return css::used::Visibility(fragment.GeneratingBox->Style()) == css::computed::Visibility::Visible;
    }

    void PaintSVGChildren(GraphicsContext &context, const SVGFragment &fragment,
                          float deviceScaleFactor) noexcept;

    /// @brief @p gradient over what has @p box as its object bounding box, painted in the space @p space
    /// takes its user space to, or null if it has no effect there.
    /// @see https://svgwg.org/svg2-draft/coords.html#ObjectBoundingBoxUnits
    KRYS_NODISCARD Maybe<SVGBrush> CreateSVGBrush(const layout::SVGGradient &gradient, const RectF &box,
                                                  AffineTransform space) noexcept
    {
      if ((gradient.IsRelativeToBox && box.IsEmpty()) || !gradient.Transform.IsInvertible())
      {
        return null;
      }
      if (gradient.IsRelativeToBox)
      {
        space.Translate(ToSizeF(box.Location()));
        space.Scale(box.Size());
      }
      return SVGGradientBrush {gradient.Gradient, space * gradient.Transform};
    }

    /// @brief @p pattern over what has @p box as its object bounding box, painted in the space @p space takes
    /// its user space to, or null if it has no effect there. Its tile is drawn as finely as @p context is.
    /// @see https://svgwg.org/svg2-draft/pservers.html#PatternNotes
    KRYS_NODISCARD Maybe<SVGBrush> CreateSVGBrush(GraphicsContext &context, const layout::SVGPattern &pattern,
                                                  const RectF &box, AffineTransform space,
                                                  float deviceScaleFactor) noexcept
    {
      auto usesBox = pattern.IsTileRelativeToBox || (!pattern.ViewBox && pattern.IsContentRelativeToBox);
      if (!pattern.Content || (usesBox && box.IsEmpty()) || (pattern.ViewBox && pattern.ViewBox->IsEmpty())
          || !pattern.Transform.IsInvertible())
      {
        return null;
      }
      auto tile = pattern.Tile;
      if (pattern.IsTileRelativeToBox)
      {
        tile.Scale(box.Width(), box.Height());
        tile.MoveBy(box.Location());
      }
      if (tile.IsEmpty())
      {
        return null;
      }
      auto contentTransform = AffineTransform {};
      if (pattern.ViewBox)
      {
        contentTransform = pattern.PreserveAspectRatio.ViewBoxTransform(*pattern.ViewBox, tile.Size());
      }
      else if (pattern.IsContentRelativeToBox)
      {
        contentTransform.Scale(box.Size());
      }
      // It's a whole number of pixels large, the nearest to its size.
      auto contextScale = context.ScaleFactor();
      auto scale = contextScale
                   * SizeF(static_cast<float>(pattern.Transform.XScale()),
                           static_cast<float>(pattern.Transform.YScale()));
      auto pixels = tile.Size() * scale;
      if (pixels.IsEmpty())
      {
        return null;
      }
      auto size = tile.Size()
                  - SizeF(ExpandedSizeI(pixels) - RoundedSizeI(pixels))
                      * (pixels - SizeF(FlooredSizeI(pixels))) / scale;
      auto image = context.CreateScaledImageBuffer(size, scale.ExpandedTo(contextScale));
      if (!image)
      {
        return null;
      }
      image->Context().ConcatTransform(contentTransform);
      PaintSVGChildren(image->Context(), *pattern.Content, deviceScaleFactor);
      space *= pattern.Transform;
      space.Translate(ToSizeF(tile.Location()));
      space.Scale(tile.Size() / image->LogicalSize());
      return Pattern::Create(SourceImage {ShareRef(*image)}, {true, true, space});
    }

    /// @brief What @p paint, the `fill` or `stroke` of the shape @p fragment, paints it with in the space @p
    /// space takes its user space to, or null if it paints nothing. @p server is the gradient or pattern it
    /// refers to, if any: where that has no effect, its colour is painted instead.
    /// @see https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
    KRYS_NODISCARD Maybe<SVGBrush> SVGBrushOf(GraphicsContext &context, const SVGFragment &fragment,
                                              const auto &paint, const SVGFragment *server,
                                              const AffineTransform &space, float deviceScaleFactor) noexcept
    {
      if (server)
      {
        const auto &box = *fragment.ObjectBoundingBox;
        const auto &resource = server->Resource->Value;
        const auto *gradient = std::get_if<layout::SVGGradient>(&resource);
        auto brush = gradient ? CreateSVGBrush(*gradient, box, space)
                              : CreateSVGBrush(context, std::get<layout::SVGPattern>(resource), box, space,
                                               deviceScaleFactor);
        if (brush)
        {
          return brush;
        }
      }
      if (auto colour = paint.TryAnyColor())
      {
        return fragment.GeneratingBox->Style().ColorResolvingCurrentColor(*colour);
      }
      return null;
    }

    void FillSVGShape(GraphicsContext &context, const SVGFragment &fragment, float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      auto brush =
        SVGBrushOf(context, fragment, style.Fill(), fragment.References ? fragment.References->Fill : nullptr,
                   {}, deviceScaleFactor);
      if (!brush)
      {
        return;
      }
      GraphicsContextStateSaver stateSaver(context);
      context.SetAlpha(style.FillOpacity().Value.Value);
      SwitchOn(
        *brush, [&](const Colour &colour) { context.SetFillColor(colour); },
        [&](const SVGGradientBrush &gradient)
        { context.SetFillGradient(gradient.Gradient, gradient.Transform); },
        [&](const Ref<Pattern> &pattern) { context.SetFillPattern(pattern); });
      context.SetFillRule(css::ConvertToPlatform(style.FillRule()));
      switch (fragment.Shape.Type)
      {
        case SVGShapeType::None:      break;
        case SVGShapeType::Rectangle: context.FillRect(*fragment.ObjectBoundingBox); break;
        case SVGShapeType::Ellipse:   context.FillEllipse(*fragment.ObjectBoundingBox); break;
        case SVGShapeType::Path:
        case SVGShapeType::Line:      context.FillPath(fragment.Shape.Path); break;
      }
    }

    /// @brief Has @p context fill with what it strokes with.
    void FillWithSVGStroke(GraphicsContext &context) noexcept
    {
      if (auto *gradient = context.StrokeGradient())
      {
        context.SetFillGradient(ShareRef(*gradient), context.StrokeGradientSpaceTransform());
      }
      else if (auto *pattern = context.StrokePattern())
      {
        context.SetFillPattern(ShareRef(*pattern));
      }
      else
      {
        context.SetFillColor(context.StrokeColor());
      }
    }

    void StrokeSVGShape(GraphicsContext &context, const SVGFragment &fragment,
                        float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      const auto &shape = fragment.Shape;
      if (shape.Stroke.Width <= 0)
      {
        return;
      }
      auto brush = SVGBrushOf(
        context, fragment, style.Stroke(), fragment.References ? fragment.References->Stroke : nullptr,
        shape.Stroke.NonScalingTransform.value_or(AffineTransform {}), deviceScaleFactor);
      if (!brush)
      {
        return;
      }
      GraphicsContextStateSaver stateSaver(context);
      if (shape.Stroke.NonScalingTransform)
      {
        auto inverse = shape.Stroke.NonScalingTransform->Inverse();
        if (!inverse)
        {
          return;
        }
        context.ConcatTransform(*inverse);
      }
      context.SetAlpha(style.StrokeOpacity().Value.Value);
      SwitchOn(
        *brush, [&](const Colour &colour) { context.SetStrokeColor(colour); },
        [&](const SVGGradientBrush &gradient)
        { context.SetStrokeGradient(gradient.Gradient, gradient.Transform); },
        [&](const Ref<Pattern> &pattern) { context.SetStrokePattern(pattern); });
      layout::ApplySVGStroke(context, shape.Stroke, style);
      if (shape.Stroke.NonScalingTransform)
      {
        auto path = SVGShapePath(fragment);
        path.Transform(*shape.Stroke.NonScalingTransform);
        context.StrokePath(path);
      }
      else if (shape.Type == SVGShapeType::Rectangle)
      {
        context.StrokeRect(*fragment.ObjectBoundingBox, shape.Stroke.Width);
      }
      else if (shape.Type == SVGShapeType::Ellipse)
      {
        context.StrokeEllipse(*fragment.ObjectBoundingBox);
      }
      else
      {
        context.StrokePath(shape.Path);
      }
      if (shape.ZeroLengthSubpaths.empty())
      {
        return;
      }
      FillWithSVGStroke(context);
      for (const auto &rect : SVGZeroLengthSubpathRects(shape))
      {
        if (style.StrokeLinecap() == css::computed::StrokeLinecap::Square)
        {
          context.FillRect(rect);
        }
        else
        {
          context.FillEllipse(rect);
        }
      }
    }

    void PaintSVGFragment(GraphicsContext &context, const SVGFragment &fragment,
                          float deviceScaleFactor) noexcept;

    void PaintSVGShape(GraphicsContext &context, const SVGFragment &fragment,
                       float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      if (style.ShapeRendering() == css::computed::ShapeRendering::CrispEdges)
      {
        context.SetShouldAntialias(false);
      }
      for (auto type : style.PaintOrder())
      {
        switch (type)
        {
          case css::computed::PaintType::Fill:   FillSVGShape(context, fragment, deviceScaleFactor); break;
          case css::computed::PaintType::Stroke: StrokeSVGShape(context, fragment, deviceScaleFactor); break;
          case css::computed::PaintType::Markers:
          {
            for (const auto &[marker, transform] : layout::SVGMarkersOf(fragment))
            {
              GraphicsContextStateSaver stateSaver(context);
              context.ConcatTransform(transform);
              PaintSVGFragment(context, *marker, deviceScaleFactor);
            }
            break;
          }
        }
      }
    }

    /// @brief Paints @p fragment's outline around @p rect.
    void PaintSVGOutline(GraphicsContext &context, const SVGFragment &fragment, const RectF &rect,
                         float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      if (!IsSVGFragmentVisible(fragment))
      {
        return;
      }
      auto outlined = LayoutRect(EnclosingRectI(rect));
      if (style.OutlineStyle() == css::computed::OutlineStyle::Auto
          && !RenderTheme::Singleton().SupportsFocusRing(style))
      {
        if (!outlined.IsEmpty())
        {
          OutlinePainter::PaintFocusRing(context, deviceScaleFactor, style, {outlined});
        }
        return;
      }
      OutlinePainter::PaintOutline(context, deviceScaleFactor, style, outlined);
    }

    /// @brief Whether @p fragment is painted as a group first, for its opacity or blend mode or to keep
    /// what's in it from blending with what's under it.
    /// @see https://svgwg.org/svg2-draft/render.html#Groups
    KRYS_NODISCARD bool IsSVGGroup(const css::ComputedStyle &style) noexcept
    {
      return !style.Opacity().IsOpaque() || style.MixBlendMode() != css::computed::MixBlendMode::Normal
             || style.Isolation() != css::computed::Isolation::Auto;
    }

    void PaintSVGChildren(GraphicsContext &context, const SVGFragment &fragment,
                          float deviceScaleFactor) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        if (child.Type != SVGFragmentType::Hidden)
        {
          PaintSVGFragment(context, child, deviceScaleFactor);
        }
      }
    }

    /// @brief Paints @p fragment, and what's in it. It's only a hidden one if that's a marker, to paint on
    /// one of a shape's vertices.
    void PaintSVGFragment(GraphicsContext &context, const SVGFragment &fragment,
                          float deviceScaleFactor) noexcept
    {
      auto isShape = fragment.Type == SVGFragmentType::Shape;
      if (fragment.HasEmptyViewBox
          || (fragment.Type == SVGFragmentType::Viewport && fragment.Viewport.IsEmpty())
          || (isShape ? fragment.Shape.Type == SVGShapeType::None || !IsSVGFragmentVisible(fragment)
                      : fragment.Children.empty()))
      {
        return;
      }
      const auto &style = fragment.GeneratingBox->Style();
      {
        GraphicsContextStateSaver stateSaver(context);
        if ((fragment.Type == SVGFragmentType::Viewport || fragment.Type == SVGFragmentType::Hidden)
            && css::computed::IsNonVisibleOverflow(style.OverflowX()))
        {
          context.Clip(fragment.Viewport);
        }
        context.ConcatTransform(fragment.Transform);
        auto isGroup = IsSVGGroup(style);
        if (isGroup)
        {
          context.Clip(SVGInkBounds(fragment));
          context.SetCompositeOperation(context.CompositeOperation(),
                                        css::ConvertToPlatform(style.MixBlendMode()));
          context.BeginTransparencyLayer(style.Opacity().Value.Value);
          context.SetCompositeOperation(context.CompositeOperation(), BlendMode::Normal);
        }
        if (isShape)
        {
          PaintSVGShape(context, fragment, deviceScaleFactor);
        }
        else
        {
          PaintSVGChildren(context, fragment, deviceScaleFactor);
        }
        if (isGroup)
        {
          context.EndTransparencyLayer();
        }
      }
      // Its outline is around what it paints, past its clips: a shape's in its own user space, and a group's
      // in its parent's.
      if (!css::computed::HasOutline(style))
      {
        return;
      }
      auto bounds = SVGInkBounds(fragment, layout::SVGInnerOutlines::Exclude);
      GraphicsContextStateSaver stateSaver(context);
      if (isShape)
      {
        context.ConcatTransform(fragment.Transform);
      }
      else
      {
        bounds = fragment.Transform.MapRect(bounds);
      }
      PaintSVGOutline(context, fragment, bounds, deviceScaleFactor);
    }

    /// @brief What @p svg, whose viewport is @p contentBox, is clipped to: the viewport, in the axes its
    /// overflow isn't visible in, or in both if it's the document's root or contains its paint.
    /// @see https://svgwg.org/svg2-draft/render.html#OverflowAndClipProperties
    KRYS_NODISCARD LayoutRect SVGViewportClip(const SVGFragment &svg, LayoutRect contentBox) noexcept
    {
      const auto &box = *svg.GeneratingBox;
      auto clipsBoth = Is<layout::InitialContainingBlock>(box.Parent()) || box.IsPaintContainmentBox();
      if (!clipsBoth && box.Style().OverflowX() == css::computed::Overflow::Visible)
      {
        ExpandToInfiniteX(contentBox);
      }
      if (!clipsBoth && box.Style().OverflowY() == css::computed::Overflow::Visible)
      {
        ExpandToInfiniteY(contentBox);
      }
      return contentBox;
    }

    /// @brief Whether @p svg, whose border box is @p borderBox, paints anything: an empty box or view box
    /// disables its rendering.
    KRYS_NODISCARD bool IsSVGRendered(const SVGFragment &svg, const LayoutRect &borderBox) noexcept
    {
      return !borderBox.IsEmpty() && !svg.HasEmptyViewBox;
    }
  }

  void PaintSVG(GraphicsContext &context, const layout::SVGRootFragment &svg, const LayoutRect &borderBox,
                const LayoutRect &contentBox, float deviceScaleFactor) noexcept
  {
    if (!IsSVGRendered(svg.Content, borderBox))
    {
      return;
    }
    GraphicsContextStateSaver stateSaver(context);
    context.Clip(SnapRectToDevicePixels(SVGViewportClip(svg.Content, contentBox), deviceScaleFactor));
    auto origin = RoundPointToDevicePixels(borderBox.Location(), deviceScaleFactor);
    context.Translate(origin.X(), origin.Y());
    context.ConcatTransform(svg.Content.Transform);
    PaintSVGChildren(context, svg.Content, deviceScaleFactor);
  }

  LayoutRect SVGPaintedBounds(const layout::SVGRootFragment &svg, const LayoutRect &borderBox,
                              const LayoutRect &contentBox) noexcept
  {
    if (!IsSVGRendered(svg.Content, borderBox))
    {
      return {};
    }
    auto bounds = EnclosingLayoutRect(svg.Content.Transform.MapRect(SVGInkBounds(svg.Content)));
    bounds.MoveBy(borderBox.Location());
    bounds.Intersect(SVGViewportClip(svg.Content, contentBox));
    return bounds;
  }
}
