#include "Krystal.Web/Painting/SVGPainter.hpp"
#include "Krystal.Paint/LayerFilter.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskLayer.hpp"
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
#include "Krystal.Web/Painting/FilterPainter.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/SVGInkBounds.hpp"
#include "Krystal.Web/Rendering/Painting/ImageQualityController.hpp"
#include "Krystal.Web/Rendering/Painting/OutlinePainter.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImageForContainer.hpp"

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
                          const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

    /// @brief What painting in a space that @p transform takes to the one @p scope is for needs.
    KRYS_NODISCARD FragmentPaintScope ScopeInSpace(FragmentPaintScope scope,
                                                   const AffineTransform &transform) noexcept
    {
      if (auto inverse = transform.Inverse())
      {
        scope.Viewport = EnclosingLayoutRect(inverse->MapRect(RectF(scope.Viewport)));
      }
      return scope;
    }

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
                                                  const FragmentPaintScope &scope,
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
      PaintSVGChildren(image->Context(), *pattern.Content, scope, deviceScaleFactor);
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
                                              const AffineTransform &space, const FragmentPaintScope &scope,
                                              float deviceScaleFactor) noexcept
    {
      if (server)
      {
        const auto &box = *fragment.ObjectBoundingBox;
        const auto &resource = server->Resource->Value;
        const auto *gradient = std::get_if<layout::SVGGradient>(&resource);
        auto brush = gradient ? CreateSVGBrush(*gradient, box, space)
                              : CreateSVGBrush(context, std::get<layout::SVGPattern>(resource), box, space,
                                               scope, deviceScaleFactor);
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

    void FillSVGShape(GraphicsContext &context, const SVGFragment &fragment, const FragmentPaintScope &scope,
                      float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      auto brush =
        SVGBrushOf(context, fragment, style.Fill(), fragment.References ? fragment.References->Fill : nullptr,
                   {}, scope, deviceScaleFactor);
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
                        const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      const auto &shape = fragment.Shape;
      if (shape.Stroke.Width <= 0)
      {
        return;
      }
      auto brush = SVGBrushOf(
        context, fragment, style.Stroke(), fragment.References ? fragment.References->Stroke : nullptr,
        shape.Stroke.NonScalingTransform.value_or(AffineTransform {}), scope, deviceScaleFactor);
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

    void PaintSVGShape(GraphicsContext &context, const SVGFragment &fragment, const FragmentPaintScope &scope,
                       float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      auto hasCrispEdges = style.ShapeRendering() == css::computed::ShapeRendering::CrispEdges;
      GraphicsContextStateSaver crispStateSaver(context, hasCrispEdges);
      if (hasCrispEdges)
      {
        context.SetShouldAntialias(false);
      }
      for (auto type : style.PaintOrder())
      {
        switch (type)
        {
          case css::computed::PaintType::Fill:
            FillSVGShape(context, fragment, scope, deviceScaleFactor);
            break;
          case css::computed::PaintType::Stroke:
            StrokeSVGShape(context, fragment, scope, deviceScaleFactor);
            break;
          case css::computed::PaintType::Markers:
          {
            for (const auto &[marker, transform] : layout::SVGMarkersOf(fragment))
            {
              GraphicsContextStateSaver stateSaver(context);
              context.ConcatTransform(transform);
              PaintSVGFragment(context, *marker, scope, deviceScaleFactor);
            }
            break;
          }
        }
      }
    }

    /// @brief Draws the image of the `<image>` @p fragment, cut to its positioning rectangle unless its
    /// overflow is visible.
    void PaintSVGImage(GraphicsContext &context, const SVGFragment &fragment) noexcept
    {
      const auto &image = *fragment.Image;
      const auto &style = fragment.GeneratingBox->Style();
      PaintSVGPlacedImage(context, image,
                          css::computed::IsNonVisibleOverflow(style.OverflowX()) ? fragment.Viewport
                                                                                 : image.Rect,
                          {css::ToPlatform<css::computed::ImageOrientation> {}(style.ImageOrientation()),
                           ImageQualityController::InterpolationQualityFor(*image.Image, style)});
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

    /// @brief The `<clipPath>` that clips @p fragment, whose object bounding box is @p box, if one does.
    KRYS_NODISCARD const SVGFragment *SVGClipPathOf(const SVGFragment &fragment, const RectF &box) noexcept
    {
      const auto *clipPath = fragment.References ? fragment.References->Effects.ClipPath : nullptr;
      return clipPath && HasSVGEffectIn(*clipPath, box) ? clipPath : nullptr;
    }

    /// @brief Clips @p context to @p clipPath, if it isn't null and one path is enough for that.
    /// @return It if not, for CutToSVGClipPath() once what it clips is painted.
    KRYS_NODISCARD const SVGFragment *ClipToSVGClipPath(GraphicsContext &context, const SVGFragment *clipPath,
                                                        const RectF &box) noexcept
    {
      auto shape = clipPath ? SVGClipPathShape(*clipPath, box) : null;
      if (!shape)
      {
        return clipPath;
      }
      ClipToSVGShape(context, *shape);
      return nullptr;
    }

    /// @brief Draws what @p draw draws, clipped to @p clipPath if it isn't null.
    void DrawClippedToSVGClipPath(GraphicsContext &context, const SVGFragment *clipPath, const RectF &box,
                                  auto &&draw) noexcept
    {
      GraphicsContextStateSaver stateSaver(context);
      clipPath = ClipToSVGClipPath(context, clipPath, box);
      if (clipPath)
      {
        context.BeginTransparencyLayer(1);
      }
      draw();
      if (clipPath)
      {
        CutToSVGClipPath(context, *clipPath, box);
        context.EndTransparencyLayer();
      }
    }

    /// @brief Fills the shape that @p fragment draws as a `<clipPath>` clips to it, itself clipped.
    void FillSVGClippingShape(GraphicsContext &context, const SVGFragment &fragment) noexcept
    {
      GraphicsContextStateSaver stateSaver(context);
      context.ConcatTransform(fragment.Transform);
      if (fragment.ClipShape)
      {
        ClipToSVGShape(context, *fragment.ClipShape);
      }
      const auto &box = *fragment.ObjectBoundingBox;
      DrawClippedToSVGClipPath(context, SVGClipPathOf(fragment, box), box,
                               [&]
                               {
                                 context.SetFillRule(
                                   css::ConvertToPlatform(fragment.GeneratingBox->Style().ClipRule()));
                                 context.FillPath(SVGShapePath(fragment));
                               });
    }

    /// @brief Whether mask layers mask @p fragment, whose object bounding box is @p box: not a lone one that
    /// refers to something that isn't a `<mask>`, or to one that has no effect on it.
    KRYS_NODISCARD bool IsSVGMasked(const SVGFragment &fragment, const RectF &box) noexcept
    {
      if (!css::HasImageInAnyLayer(fragment.GeneratingBox->Style().MaskLayers()))
      {
        return false;
      }
      auto masks =
        fragment.References ? Span(fragment.References->Effects.Masks) : Span<const SVGFragment *const> {};
      return masks.size() != 1 || (masks.front() && HasSVGEffectIn(*masks.front(), box));
    }

    /// @brief Whether @p fragment is painted as a group first, for its opacity or its blend mode.
    /// @see https://svgwg.org/svg2-draft/render.html#Groups
    KRYS_NODISCARD bool IsSVGGroup(const css::ComputedStyle &style) noexcept
    {
      return !style.Opacity().IsOpaque() || style.MixBlendMode() != css::computed::MixBlendMode::Normal;
    }

    /// @brief Whether @p fragment establishes a stacking context, which what's in it doesn't blend past.
    /// @see https://svgwg.org/svg2-draft/render.html#EstablishingStackingContex
    KRYS_NODISCARD bool IsSVGStackingContext(const SVGFragment &fragment) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      switch (fragment.Type)
      {
        case SVGFragmentType::Use:
        case SVGFragmentType::ForeignObject:
        // It's a marker, if it's painted.
        case SVGFragmentType::Hidden:        return true;
        case SVGFragmentType::Viewport:
          if (style.OverflowX() != css::computed::Overflow::Visible
              || style.OverflowY() != css::computed::Overflow::Visible)
          {
            return true;
          }
          break;
        default: break;
      }
      return IsSVGGroup(style) || style.Isolation() != css::computed::Isolation::Auto
             || !style.ClipPath().IsNone() || css::computed::HasMask(style) || !style.Filter().IsNone()
             || style.WillChange().CanCreateStackingContext();
    }

    void PaintSVGChildren(GraphicsContext &context, const SVGFragment &fragment,
                          const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        if (child.Type != SVGFragmentType::Hidden)
        {
          PaintSVGFragment(context, child, scope, deviceScaleFactor);
        }
      }
    }
  }

  void PaintSVGPlacedImage(GraphicsContext &context, const layout::SVGPlacedImage &placed,
                           const RectF &visible, ImagePaintingOptions options) noexcept
  {
    const auto &[placedImage, rect, containerSize, preserveAspectRatio, url] = placed;
    auto image = placedImage;
    auto source = RectF {{}, image->Size(options.Orientation())};
    auto *svgImage = DynamicDowncast<SVGImage>(*image);
    if (svgImage)
    {
      image = SVGImageForContainer::Create(svgImage, containerSize, 1.f, url, preserveAspectRatio);
      source = {{}, containerSize};
    }
    auto destination = rect;
    GraphicsContextStateSaver stateSaver(context, svgImage);
    if (!visible.Contains(rect))
    {
      destination.Intersect(visible);
      auto scale = source.Size() / rect.Size();
      auto offset = destination.Location() - rect.Location();
      source = {{offset.Width() * scale.Width(), offset.Height() * scale.Height()},
                destination.Size() * scale};
      if (svgImage)
      {
        // It would draw as far as whole pixels go.
        context.Clip(destination);
      }
    }
    (void)context.DrawImage(*image, destination, source, options);
  }

  void PaintSVGFragment(GraphicsContext &context, const SVGFragment &fragment,
                        const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    auto isShape = fragment.Type == SVGFragmentType::Shape;
    auto isImage = fragment.Type == SVGFragmentType::Image;
    auto isForeign = fragment.Type == SVGFragmentType::ForeignObject;
    auto filtered = FilteredBoxOf(fragment);
    auto filterEffect = FilterEffectOn(filtered);
    // A filter draws even if what it's on holds nothing.
    if (fragment.HasEmptyViewBox || filterEffect == layout::FilterEffect::Hides
        || (fragment.Type == SVGFragmentType::Viewport && fragment.Viewport.IsEmpty())
        || (isShape     ? !IsSVGShapePainted(fragment)
            : isImage   ? !IsSVGImagePainted(fragment)
            : isForeign ? !fragment.ForeignContent
                        : fragment.Children.empty() && filterEffect == layout::FilterEffect::None))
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
      if (fragment.ClipShape)
      {
        ClipToSVGShape(context, *fragment.ClipShape);
      }
      auto box = fragment.ObjectBoundingBox.value_or(RectF {});
      const auto *clipPath = ClipToSVGClipPath(context, SVGClipPathOf(fragment, box), box);
      auto isMasked = IsSVGMasked(fragment, box);
      auto isGroup = IsSVGGroup(style) || clipPath || isMasked
                     || (IsSVGStackingContext(fragment) && HasBlendedContent(fragment));
      if (isGroup)
      {
        context.Clip(SVGInkBounds(fragment, scope, deviceScaleFactor));
        context.SetCompositeOperation(context.CompositeOperation(),
                                      css::ConvertToPlatform(style.MixBlendMode()));
        context.BeginTransparencyLayer(style.Opacity().Value.Value);
        context.SetCompositeOperation(context.CompositeOperation(), BlendMode::Normal);
      }
      auto paintContent = [&](GraphicsContext &contentContext)
      {
        if (isShape)
        {
          PaintSVGShape(contentContext, fragment, scope, deviceScaleFactor);
        }
        else if (isImage)
        {
          PaintSVGImage(contentContext, fragment);
        }
        else
        {
          auto contentScope = ScopeInSpace(scope, fragment.Transform);
          contentScope.IsTransformed |=
            fragment.Type != SVGFragmentType::Viewport && !fragment.Transform.IsIdentity();
          (isForeign ? PaintForeignContent : PaintSVGChildren)(contentContext, fragment, contentScope,
                                                               deviceScaleFactor);
        }
      };
      if (filterEffect == layout::FilterEffect::Filters)
      {
        PaintFiltered(context, filtered, SVGContentInkBounds(fragment, scope, deviceScaleFactor), scope,
                      deviceScaleFactor, paintContent);
      }
      else
      {
        paintContent(context);
      }
      if (isMasked)
      {
        PaintSVGMaskLayers(context, fragment, scope, deviceScaleFactor);
      }
      if (clipPath)
      {
        CutToSVGClipPath(context, *clipPath, box);
      }
      if (isGroup)
      {
        context.EndTransparencyLayer();
      }
    }
    // Its outline is around what it paints, past its clips: a shape's or image's in its own user space, and
    // a group's in its parent's. A foreign object's box paints its own.
    if (isForeign || !css::computed::HasOutline(style))
    {
      return;
    }
    auto bounds = SVGInkBounds(fragment, scope, deviceScaleFactor, SVGInnerOutlines::Exclude);
    GraphicsContextStateSaver stateSaver(context);
    if (isShape || isImage)
    {
      context.ConcatTransform(fragment.Transform);
    }
    else
    {
      bounds = fragment.Transform.MapRect(bounds);
    }
    PaintSVGOutline(context, fragment, bounds, deviceScaleFactor);
  }

  namespace
  {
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
                const LayoutRect &contentBox, const FragmentPaintScope &scope,
                float deviceScaleFactor) noexcept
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
    PaintSVGChildren(
      context, svg.Content,
      ScopeInSpace(scope, AffineTransform::CreateTranslation(ToSizeF(origin)) * svg.Content.Transform),
      deviceScaleFactor);
  }

  bool HasBlendedContent(const SVGFragment &fragment) noexcept
  {
    return std::ranges::any_of(fragment.Children,
                               [](const SVGFragment &child)
                               {
                                 return child.Type != SVGFragmentType::Hidden
                                        && (child.GeneratingBox->Style().MixBlendMode()
                                              != css::computed::MixBlendMode::Normal
                                            || (!IsSVGStackingContext(child) && HasBlendedContent(child)));
                               });
  }

  void ClipToSVGShape(GraphicsContext &context, const layout::SVGClipShape &shape) noexcept
  {
    if (shape.Path.IsEmpty())
    {
      context.Clip(RectF {});
      return;
    }
    context.ClipPath(shape.Path, shape.WindRule);
  }

  void CutToSVGClipPath(GraphicsContext &context, const SVGFragment &clipPath, const RectF &box) noexcept
  {
    GraphicsContextStateSaver stateSaver(context);
    context.SetCompositeOperation(CompositeOperator::DestinationIn);
    context.BeginTransparencyLayer(1);
    context.SetCompositeOperation(CompositeOperator::SourceOver);
    // Its own clip path is outside its transform, and in the box of what it clips, as in Chrome and Firefox.
    if (auto shape = layout::SVGClipShapeIn(clipPath.GeneratingBox->Style(), box))
    {
      ClipToSVGShape(context, *shape);
    }
    DrawClippedToSVGClipPath(context, SVGClipPathOf(clipPath, box), box,
                             [&]
                             {
                               context.ConcatTransform(SVGContentTransformIn(clipPath, box));
                               context.SetFillColor(SRGBA<uint8>(0, 0, 0));
                               for (const auto &[shape, use] : SVGClippingShapesOf(clipPath))
                               {
                                 if (!use)
                                 {
                                   FillSVGClippingShape(context, *shape);
                                   continue;
                                 }
                                 GraphicsContextStateSaver useStateSaver(context);
                                 context.ConcatTransform(use->Transform);
                                 if (use->ClipShape)
                                 {
                                   ClipToSVGShape(context, *use->ClipShape);
                                 }
                                 const auto &useBox = *use->ObjectBoundingBox;
                                 DrawClippedToSVGClipPath(context, SVGClipPathOf(*use, useBox), useBox,
                                                          [&] { FillSVGClippingShape(context, *shape); });
                               }
                             });
    context.EndTransparencyLayer();
  }

  void PaintSVGMask(GraphicsContext &context, const SVGFragment &mask, const RectF &box,
                    css::computed::MaskMode mode, CompositeOperator compositeOperator,
                    const FragmentPaintScope &scope, float deviceScaleFactor) noexcept
  {
    const auto &style = mask.GeneratingBox->Style();
    GraphicsContextStateSaver stateSaver(context);
    context.SetCompositeOperation(compositeOperator);
    if (mode == css::computed::MaskMode::Luminance
        || (mode == css::computed::MaskMode::MatchSource
            && style.MaskType() == css::computed::MaskType::Luminance))
    {
      context.SetLayerFilter(LayerFilter::LuminanceToAlpha(style.ColorInterpolation()
                                                               == css::computed::ColorInterpolation::LinearRGB
                                                             ? FilterColourSpace::LinearSRGB
                                                             : FilterColourSpace::SRGB));
    }
    context.BeginTransparencyLayer(1);
    context.SetCompositeOperation(CompositeOperator::SourceOver);
    context.Clip(SVGMaskRegion(mask, box));
    context.ConcatTransform(SVGContentTransformIn(mask, box));
    PaintSVGChildren(context, mask, scope, deviceScaleFactor);
    context.EndTransparencyLayer();
  }

  LayoutRect SVGPaintedBounds(const layout::SVGRootFragment &svg, const LayoutRect &borderBox,
                              const LayoutRect &contentBox, const FragmentPaintScope &scope,
                              float deviceScaleFactor) noexcept
  {
    if (!IsSVGRendered(svg.Content, borderBox))
    {
      return {};
    }
    auto bounds =
      EnclosingLayoutRect(svg.Content.Transform.MapRect(SVGInkBounds(svg.Content, scope, deviceScaleFactor)));
    bounds.MoveBy(borderBox.Location());
    bounds.Intersect(SVGViewportClip(svg.Content, contentBox));
    return bounds;
  }
}
