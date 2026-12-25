#include "Krystal.Web/Painting/SVG/SVGBrush.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGResource.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"

namespace krys::web::painting
{
  namespace
  {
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

    /// @brief @p pattern in the space that @p space takes the one it's in to.
    KRYS_NODISCARD Ref<Pattern> MoveSVGPattern(const Ref<Pattern> &pattern,
                                               const AffineTransform &space) noexcept
    {
      if (space.IsIdentity())
      {
        return pattern;
      }
      auto parameters = pattern->GetParameters();
      parameters.PatternSpaceTransform = space * parameters.PatternSpaceTransform;
      return Pattern::Create(SourceImage {pattern->TileImage()}, parameters);
    }
  }

  Maybe<SVGBrush> SVGBrushOf(GraphicsContext &context, const SVGPaintSource &source,
                             const AffineTransform &space, const FragmentPaintScope &scope,
                             float deviceScaleFactor) noexcept
  {
    if (source.Paint.IsContext())
    {
      if (!scope.PaintContext)
      {
        return null;
      }
      // The context element's paint, as it is there: with its box and user space. But `currentcolor` is that
      // of what's painted, as in Chrome.
      const auto &[element, elementSpace, outer] = *scope.PaintContext;
      const auto &style = element->GeneratingBox->Style();
      const auto *references = element->References.get();
      auto isFill = source.Paint.IsContextFill();
      auto elementScope = scope;
      elementScope.PaintContext = outer ? Maybe(*outer) : null;
      return SVGBrushOf(context,
                        {.Style = source.Style,
                         .Paint = isFill ? style.Fill() : style.Stroke(),
                         .Server = !references ? nullptr
                                   : isFill    ? references->Fill
                                               : references->Stroke,
                         .Box = element->ObjectBoundingBox.value_or(RectF {})},
                        space * elementSpace, elementScope, deviceScaleFactor);
    }
    if (source.Server)
    {
      const auto &resource = source.Server->Resource->Value;
      const auto *gradient = std::get_if<layout::SVGGradient>(&resource);
      auto brush = gradient ? CreateSVGBrush(*gradient, source.Box, space)
                            : CreateSVGBrush(context, std::get<layout::SVGPattern>(resource), source.Box,
                                             space, scope.WithoutPaintContext(), deviceScaleFactor);
      if (brush)
      {
        return brush;
      }
    }
    if (auto colour = source.Paint.TryAnyColor())
    {
      return source.Style.ColorResolvingCurrentColor(*colour);
    }
    return null;
  }

  void SetSVGFill(GraphicsContext &context, const SVGBrush &brush, const AffineTransform &space) noexcept
  {
    SwitchOn(
      brush, [&](const Colour &colour) { context.SetFillColor(colour); },
      [&](const SVGGradientBrush &gradient)
      { context.SetFillGradient(gradient.Gradient, space * gradient.Transform); },
      [&](const Ref<Pattern> &pattern) { context.SetFillPattern(MoveSVGPattern(pattern, space)); });
  }

  void SetSVGStroke(GraphicsContext &context, const SVGBrush &brush) noexcept
  {
    SwitchOn(
      brush, [&](const Colour &colour) { context.SetStrokeColor(colour); },
      [&](const SVGGradientBrush &gradient)
      { context.SetStrokeGradient(gradient.Gradient, gradient.Transform); },
      [&](const Ref<Pattern> &pattern) { context.SetStrokePattern(pattern); });
  }
}
