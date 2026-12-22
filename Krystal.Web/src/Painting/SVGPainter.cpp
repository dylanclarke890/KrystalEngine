#include "Krystal.Web/Painting/SVGPainter.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/Layout/FormattingContexts/SVG/SVGLayout.hpp"
#include "Krystal.Web/Layout/Fragments/SVGFragment.hpp"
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

    KRYS_NODISCARD bool IsSVGFragmentVisible(const SVGFragment &fragment) noexcept
    {
      return css::used::Visibility(fragment.GeneratingBox->Style()) == css::computed::Visibility::Visible;
    }

    /// @brief The colour @p paint, a `fill` or `stroke` of @p style, paints with, or null if it's none.
    KRYS_NODISCARD Maybe<Colour> SVGPaintColour(const auto &paint, const css::ComputedStyle &style) noexcept
    {
      // FIXME: Paint servers.
      if (auto colour = paint.TryAnyColor())
      {
        return style.ColorResolvingCurrentColor(*colour);
      }
      return null;
    }

    void FillSVGShape(GraphicsContext &context, const SVGFragment &fragment) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      auto colour = SVGPaintColour(style.Fill(), style);
      if (!colour)
      {
        return;
      }
      context.SetAlpha(style.FillOpacity().Value.Value);
      context.SetFillColor(*colour);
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

    void StrokeSVGShape(GraphicsContext &context, const SVGFragment &fragment) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      const auto &shape = fragment.Shape;
      auto colour = SVGPaintColour(style.Stroke(), style);
      if (!colour || shape.Stroke.Width <= 0)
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
      context.SetStrokeColor(*colour);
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

    void PaintSVGShape(GraphicsContext &context, const SVGFragment &fragment) noexcept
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
          case css::computed::PaintType::Fill:    FillSVGShape(context, fragment); break;
          case css::computed::PaintType::Stroke:  StrokeSVGShape(context, fragment); break;
          // FIXME: Markers.
          case css::computed::PaintType::Markers: break;
        }
      }
    }

    /// @brief Paints @p fragment's outline around @p rect.
    void PaintSVGOutline(GraphicsContext &context, const SVGFragment &fragment, const RectF &rect,
                         float deviceScaleFactor) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      if (!css::computed::HasOutline(style) || !IsSVGFragmentVisible(fragment))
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

    void PaintSVGFragment(GraphicsContext &context, const SVGFragment &fragment,
                          float deviceScaleFactor) noexcept;

    void PaintSVGChildren(GraphicsContext &context, const SVGFragment &fragment,
                          float deviceScaleFactor) noexcept
    {
      for (const auto &child : fragment.Children)
      {
        PaintSVGFragment(context, child, deviceScaleFactor);
      }
    }

    void PaintSVGFragment(GraphicsContext &context, const SVGFragment &fragment,
                          float deviceScaleFactor) noexcept
    {
      auto isShape = fragment.Type == SVGFragmentType::Shape;
      if (fragment.Type == SVGFragmentType::Hidden || fragment.HasEmptyViewBox
          || (fragment.Type == SVGFragmentType::Viewport && fragment.Viewport.IsEmpty())
          || (isShape ? fragment.Shape.Type == SVGShapeType::None || !IsSVGFragmentVisible(fragment)
                      : fragment.Children.empty()))
      {
        return;
      }
      const auto &style = fragment.GeneratingBox->Style();
      auto bounds = SVGInkBounds(fragment);
      {
        GraphicsContextStateSaver stateSaver(context);
        if (fragment.Type == SVGFragmentType::Viewport
            && css::computed::IsNonVisibleOverflow(style.OverflowX()))
        {
          context.Clip(fragment.Viewport);
        }
        context.ConcatTransform(fragment.Transform);
        auto isGroup = IsSVGGroup(style);
        if (isGroup)
        {
          context.Clip(bounds);
          context.SetCompositeOperation(context.CompositeOperation(),
                                        css::ConvertToPlatform(style.MixBlendMode()));
          context.BeginTransparencyLayer(style.Opacity().Value.Value);
          context.SetCompositeOperation(context.CompositeOperation(), BlendMode::Normal);
        }
        if (isShape)
        {
          PaintSVGShape(context, fragment);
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
