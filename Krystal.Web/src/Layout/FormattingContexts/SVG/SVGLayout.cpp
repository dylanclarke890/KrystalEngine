#include "Krystal.Web/Layout/FormattingContexts/SVG/SVGLayout.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Rendering/SVG/SVGPathData.hpp"
#include "Krystal.Web/Rendering/SVG/SVGSubpathData.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGCircleElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGClipPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGDefsElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGradientElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGMarkerElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGMaskElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPatternElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSwitchElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSymbolElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace krys::web::layout
{
  namespace
  {
    KRYS_NODISCARD bool HasSVGStroke(const SVGFragment &fragment) noexcept
    {
      return !fragment.GeneratingBox->Style().Stroke().IsNone();
    }

    /// @brief How far a stroke of @p width around @p shape might reach from it, going by the longest its
    /// miters and square caps could be.
    /// @see https://drafts.csswg.org/css-masking-1/#compute-stroke-bounding-box
    KRYS_NODISCARD float SVGStrokeReach(const SVGShape &shape, const css::ComputedStyle &style) noexcept
    {
      auto reach = shape.Stroke.Width / 2;
      if (shape.Type != SVGShapeType::Path && shape.Type != SVGShapeType::Line)
      {
        return reach;
      }
      auto capReach =
        style.StrokeLinecap() == css::computed::StrokeLinecap::Square ? std::numbers::sqrt2_v<float> : 1.f;
      auto miterReach =
        shape.Type == SVGShapeType::Path && style.StrokeLinejoin() == css::computed::StrokeLinejoin::Miter
          ? style.StrokeMiterLimit().Value.Value
          : 1.f;
      return reach * std::max(capReach, miterReach);
    }

    /// @brief @p bounds of a shape's stroke in the space it's stroked in, with those of the dots of its
    /// subpaths with no length, taken back to its user space and united with its object bounding box.
    KRYS_NODISCARD RectF UniteStrokeBounds(const SVGFragment &fragment, RectF bounds) noexcept
    {
      for (const auto &dot : SVGZeroLengthSubpathRects(fragment.Shape))
      {
        bounds.Unite(dot);
      }
      auto united = *fragment.ObjectBoundingBox;
      if (const auto &transform = fragment.Shape.Stroke.NonScalingTransform)
      {
        auto inverse = transform->Inverse();
        bounds = inverse ? inverse->MapRect(bounds) : RectF {};
      }
      if (!bounds.IsNaN())
      {
        united.Unite(bounds);
      }
      return united;
    }

    KRYS_NODISCARD RectF SVGShapeStrokeBounds(const SVGFragment &fragment) noexcept
    {
      const auto &shape = fragment.Shape;
      const auto &stroke = shape.Stroke;
      if (!HasSVGStroke(fragment))
      {
        return *fragment.ObjectBoundingBox;
      }
      if ((shape.Type == SVGShapeType::Rectangle || shape.Type == SVGShapeType::Ellipse)
          && !stroke.NonScalingTransform)
      {
        auto bounds = *fragment.ObjectBoundingBox;
        bounds.Inflate(stroke.Width / 2);
        return bounds;
      }
      auto path = SVGShapePath(fragment);
      if (stroke.NonScalingTransform)
      {
        path.Transform(*stroke.NonScalingTransform);
      }
      return UniteStrokeBounds(
        fragment,
        path.StrokeBoundingRect([&](GraphicsContext &context)
                                { ApplySVGStroke(context, stroke, fragment.GeneratingBox->Style()); }));
    }

    /// @brief How far @p fragment's outline reaches past what it paints.
    KRYS_NODISCARD float SVGOutlineReach(const SVGFragment &fragment) noexcept
    {
      const auto &style = fragment.GeneratingBox->Style();
      if (!css::computed::HasOutline(style))
      {
        return 0.f;
      }
      auto zoom = style.UsedZoomForLength();
      return std::max(
        0.f, css::ToUsed<float>(style.OutlineWidth(), zoom) + css::ToUsed<float>(style.OutlineOffset(), zoom));
    }

    /// @brief The union of what @p boundsOf gives for each rendered child of @p fragment, in its user space.
    KRYS_NODISCARD RectF UniteSVGChildren(const SVGFragment &fragment, auto &&boundsOf) noexcept
    {
      auto united = RectF {};
      for (const auto &child : fragment.Children)
      {
        if (child.Type == SVGFragmentType::Hidden || !child.ObjectBoundingBox)
        {
          continue;
        }
        auto bounds = child.Transform.MapRect(boundsOf(child));
        if (!bounds.IsNaN())
        {
          united.Unite(bounds);
        }
      }
      return united;
    }

    /// @brief Lays out one outermost `<svg>`'s content.
    class SVGLayout
    {
    private:
      const BoxTree &_tree;

    public:
      explicit SVGLayout(const BoxTree &tree) noexcept : _tree(tree)
      {
      }

      KRYS_NODISCARD SVGFragment LayOutRoot(const ElementBox &box, const LayoutRect &contentBox) const noexcept
      {
        auto &svg = Downcast<SVGSvgElement>(ElementOf(box));
        auto zoom = box.Style().UsedZoom();
        SVGFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr(&box);
        fragment.Type = SVGFragmentType::Root;
        fragment.HasEmptyViewBox = svg.HasEmptyViewBox();
        fragment.Viewport = RectF(contentBox);
        fragment.Viewport.Scale(1 / zoom);
        auto contentTransform = LayOutViewportContent(fragment, svg);
        auto translation = svg.CurrentTranslateValue();
        fragment.Transform =
          AffineTransform(zoom, 0, 0, zoom, contentBox.X() + translation.X(), contentBox.Y() + translation.Y())
          * contentTransform;
        SetNonScalingTransforms(fragment, contentTransform);
        return fragment;
      }

    private:
      KRYS_NODISCARD SVGElement &ElementOf(const ElementBox &box) const noexcept
      {
        return Downcast<SVGElement>(*_tree.GeneratingElement(box));
      }

      /// @brief Lays out what's in @p svg, whose viewport is @p fragment's.
      /// @return What takes its user space to its viewport's.
      AffineTransform LayOutViewportContent(SVGFragment &fragment, const SVGSvgElement &svg) const noexcept
      {
        // Percentages in it are of its view box, or without one of its viewport.
        // @see https://svgwg.org/svg2-draft/coords.html#Units
        auto viewBox = svg.CurrentViewBoxRect();
        LayOutChildren(fragment, viewBox.IsEmpty() ? fragment.Viewport.Size() : viewBox.Size());
        return svg.ViewBoxToViewTransform(fragment.Viewport.Width(), fragment.Viewport.Height());
      }

      void LayOutChildren(SVGFragment &fragment, SizeF viewport) const noexcept
      {
        const auto *content = fragment.GeneratingBox->ReplacedContent();
        for (auto *child = (content ? *content : *fragment.GeneratingBox).FirstChild(); child;
             child = child->NextSibling())
        {
          fragment.Children.push_back(LayOut(Downcast<ElementBox>(*child), viewport));
        }
        // The union of its children's, even those with no area.
        for (const auto &child : fragment.Children)
        {
          if (child.Type == SVGFragmentType::Hidden || !child.ObjectBoundingBox)
          {
            continue;
          }
          auto bounds = child.Transform.MapRect(*child.ObjectBoundingBox);
          if (bounds.IsNaN())
          {
            continue;
          }
          if (fragment.ObjectBoundingBox)
          {
            fragment.ObjectBoundingBox->UniteEvenIfEmpty(bounds);
          }
          else
          {
            fragment.ObjectBoundingBox = bounds;
          }
        }
      }

      /// @brief Lays out @p box in @p viewport, the size of the viewport it's in.
      KRYS_NODISCARD SVGFragment LayOut(const ElementBox &box, SizeF viewport) const noexcept
      {
        auto &element = ElementOf(box);
        auto lengths = svg::LengthContext(&element, viewport);
        SVGFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr(&box);
        fragment.Type = *SVGFragmentTypeOf(element, box.Style().Display());
        switch (fragment.Type)
        {
          case SVGFragmentType::Root:   krys_unreachable();
          case SVGFragmentType::Hidden: LayOutChildren(fragment, viewport); break;
          case SVGFragmentType::Container:
          {
            LayOutChildren(fragment, viewport);
            // What a `<use>` shows is moved by its x and y, inside its transform.
            // @see https://svgwg.org/svg2-draft/struct.html#UseLayout
            fragment.Transform = LocalTransform(fragment, element, viewport);
            if (const auto *use = PlacingUseElement(element))
            {
              fragment.Transform.Translate(use->X().Value(lengths), use->Y().Value(lengths));
            }
            break;
          }
          case SVGFragmentType::Viewport:
          {
            const auto &svg = Downcast<SVGSvgElement>(element);
            fragment.HasEmptyViewBox = svg.HasEmptyViewBox();
            fragment.Viewport = RectF(svg.X().Value(lengths), svg.Y().Value(lengths),
                                      svg.Width().Value(lengths), svg.Height().Value(lengths));
            auto contentTransform = LayOutViewportContent(fragment, svg);
            fragment.Transform = AffineTransform::CreateTranslation(ToSizeF(fragment.Viewport.Location()))
                                 * contentTransform;
            break;
          }
          case SVGFragmentType::Shape:
          {
            LayOutShape(fragment, element, lengths);
            fragment.Transform = LocalTransform(fragment, element, viewport);
            break;
          }
        }
        return fragment;
      }

      /// @brief The `<use>` whose x and y move @p element, if any: itself, or the one that the `<g>` holding
      /// what it shows, inside another's shadow tree, stands for.
      KRYS_NODISCARD static const SVGUseElement *PlacingUseElement(const SVGElement &element) noexcept
      {
        if (const auto *use = DynamicDowncast<SVGUseElement>(element))
        {
          return use;
        }
        const auto *original =
          element.IsInShadowTree() && Is<SVGGElement>(element) ? element.CorrespondingElement() : nullptr;
        return original ? DynamicDowncast<SVGUseElement>(*original) : nullptr;
      }

      /// @brief The transform its transform properties and attribute give @p fragment, whose bounds are laid
      /// out.
      KRYS_NODISCARD static AffineTransform LocalTransform(const SVGFragment &fragment,
                                                           const SVGElement &element, SizeF viewport) noexcept
      {
        const auto &style = fragment.GeneratingBox->Style();
        auto referenceBox = RectF {};
        switch (css::computed::ToGeometryBox(style.TransformBox()))
        {
          case css::computed::GeometryBox::ContentBox:
          case css::computed::GeometryBox::PaddingBox:
          case css::computed::GeometryBox::FillBox:
            referenceBox = fragment.ObjectBoundingBox.value_or(RectF {});
            break;
          case css::computed::GeometryBox::BoxMissing:
          case css::computed::GeometryBox::BorderBox:
          case css::computed::GeometryBox::MarginBox:
          case css::computed::GeometryBox::StrokeBox: referenceBox = SVGStrokeBoundingBox(fragment); break;
          case css::computed::GeometryBox::ViewBox:   referenceBox.SetSize(viewport); break;
        }
        auto data = TransformOperationData(referenceBox, null, true);
        data.Zoom = style.UsedZoomForLength();
        return Downcast<SVGGraphicsElement>(element).AnimatedLocalTransform(style, data);
      }

      static void LayOutShape(SVGFragment &fragment, const SVGElement &element,
                              const svg::LengthContext &lengths) noexcept
      {
        const auto &style = fragment.GeneratingBox->Style();
        auto &shape = fragment.Shape;
        auto path = PathFromShape(element, &style, lengths);
        if (path.IsEmpty())
        {
          return;
        }
        fragment.ObjectBoundingBox = path.BoundingRect();
        if (Is<SVGCircleElement>(element) || Is<SVGEllipseElement>(element))
        {
          shape.Type = SVGShapeType::Ellipse;
        }
        else if (Is<SVGRectElement>(element)
                 && std::ranges::none_of(path.PaintPath().Verbs(), [](PathVerb verb)
                                         { return verb == PathVerb::QuadTo || verb == PathVerb::CubicTo; }))
        {
          shape.Type = SVGShapeType::Rectangle;
        }
        else
        {
          shape.Type = path.DefinitelySingleLine() ? SVGShapeType::Line : SVGShapeType::Path;
          shape.Path = path;
        }
        LayOutStroke(shape, path, element, style, lengths);
      }

      static void LayOutStroke(SVGShape &shape, const Path &path, const SVGElement &element,
                               const css::ComputedStyle &style, const svg::LengthContext &lengths) noexcept
      {
        if (style.Stroke().IsNone())
        {
          return;
        }
        auto &stroke = shape.Stroke;
        auto zoom = style.UsedZoomForLength();
        auto width = lengths.ValueForLength(style.StrokeWidth(), zoom);
        stroke.Width = std::isnan(width) ? 0.f : width;
        if (!style.StrokeDashArray().IsNone())
        {
          // Dashes are distances along the path, in `pathLength`'s units if the shape has one.
          const auto &geometry = Downcast<SVGGeometryElement>(element);
          auto length = geometry.PathLength() ? path.Length() : 0.f;
          for (const auto &dash : style.StrokeDashArray())
          {
            stroke.Dashes.push_back(
              geometry.ScaleDistanceAlongPath(lengths.ValueForLength(dash, zoom), length));
          }
          if (std::ranges::none_of(stroke.Dashes, [](float dash) { return dash > 0; }))
          {
            stroke.Dashes.clear();
          }
          stroke.DashOffset =
            geometry.ScaleDistanceAlongPath(lengths.ValueForLength(style.StrokeDashOffset(), zoom), length);
        }
        // A subpath with no length is only a cap, if that isn't butt.
        // @see https://svgwg.org/svg2-draft/painting.html#LineCaps
        if (stroke.Width && style.StrokeLinecap() != css::computed::StrokeLinecap::Butt)
        {
          auto finder = SVGSubpathData(shape.ZeroLengthSubpaths);
          for (const auto &segment : shape.Path.PaintPath().Segments())
          {
            SVGSubpathData::UpdateFromPathSegment(finder, segment);
          }
          finder.PathIsDone();
        }
      }

      /// @brief Gives the shapes in @p fragment with non-scaling strokes @p transform, which takes its user
      /// space to the outermost `<svg>`'s, combined with theirs.
      /// @see https://svgwg.org/svg2-draft/coords.html#VectorEffects
      static void SetNonScalingTransforms(SVGFragment &fragment, const AffineTransform &transform) noexcept
      {
        if (fragment.Type == SVGFragmentType::Shape
            && fragment.GeneratingBox->Style().VectorEffect()
                 == css::computed::VectorEffect::NonScalingStroke)
        {
          fragment.Shape.Stroke.NonScalingTransform = transform;
        }
        for (auto &child : fragment.Children)
        {
          SetNonScalingTransforms(child, transform * child.Transform);
        }
      }
    };
  }

  Maybe<SVGFragmentType> SVGFragmentTypeOf(const SVGElement &element,
                                           css::computed::Display display) noexcept
  {
    if (Is<SVGGElement>(element))
    {
      // What's in a group that isn't displayed can still be referred to.
      return display == css::computed::Display::None ? SVGFragmentType::Hidden : SVGFragmentType::Container;
    }
    if (Is<SVGAElement>(element) || Is<SVGSwitchElement>(element) || Is<SVGUseElement>(element))
    {
      return SVGFragmentType::Container;
    }
    if (Is<SVGSvgElement>(element))
    {
      return SVGFragmentType::Viewport;
    }
    if (Is<SVGGeometryElement>(element))
    {
      return SVGFragmentType::Shape;
    }
    if (Is<SVGDefsElement>(element) || Is<SVGSymbolElement>(element) || Is<SVGClipPathElement>(element)
        || Is<SVGMaskElement>(element) || Is<SVGPatternElement>(element) || Is<SVGMarkerElement>(element)
        || Is<SVGGradientElement>(element) || Is<SVGFilterElement>(element))
    {
      return SVGFragmentType::Hidden;
    }
    // FIXME: Images, foreign objects and text.
    return null;
  }

  SVGRootFragment::SVGRootFragment(SVGFragment content) noexcept : Content(krys::move(content))
  {
  }

  SVGRootFragment::~SVGRootFragment() noexcept = default;

  void LayOutSVGContents(BoxFragment &fragment, const BoxTree &tree) noexcept
  {
    const auto &box = *fragment.GeneratingBox;
    if (box.IsReplacedBox())
    {
      if (const auto *element = tree.GeneratingElement(box); element && Is<SVGElement>(*element))
      {
        fragment.SVG = CreateRefPtr<const SVGRootFragment>(
          SVGLayout(tree).LayOutRoot(Downcast<ElementBox>(box), fragment.ContentBoxRect));
      }
      return;
    }
    for (auto &child : fragment.Children)
    {
      LayOutSVGContents(child, tree);
    }
  }

  void ApplySVGStroke(GraphicsContext &context, const SVGStroke &stroke,
                      const css::ComputedStyle &style) noexcept
  {
    context.SetStrokeThickness(stroke.Width);
    context.SetLineCap(css::ConvertToPlatform(style.StrokeLinecap()));
    context.SetLineJoin(css::ConvertToPlatform(style.StrokeLinejoin()));
    context.SetMiterLimit(style.StrokeMiterLimit().Value.Value);
    if (stroke.Dashes.empty())
    {
      context.SetLineStyle(LineStyle::Solid);
    }
    else
    {
      context.SetLineDash(stroke.Dashes, stroke.DashOffset);
    }
  }

  Path SVGShapePath(const SVGFragment &fragment) noexcept
  {
    // A rectangle or ellipse fills its object bounding box.
    auto path = Path {};
    switch (fragment.Shape.Type)
    {
      case SVGShapeType::None:      break;
      case SVGShapeType::Rectangle: path.AddRect(*fragment.ObjectBoundingBox); break;
      case SVGShapeType::Ellipse:   path.AddEllipseInRect(*fragment.ObjectBoundingBox); break;
      case SVGShapeType::Path:
      case SVGShapeType::Line:      return fragment.Shape.Path;
    }
    return path;
  }

  List<RectF> SVGZeroLengthSubpathRects(const SVGShape &shape) noexcept
  {
    List<RectF> rects;
    auto width = shape.Stroke.Width;
    for (auto point : shape.ZeroLengthSubpaths)
    {
      if (shape.Stroke.NonScalingTransform)
      {
        point = shape.Stroke.NonScalingTransform->MapPoint(point);
      }
      rects.push_back({point.X() - width / 2, point.Y() - width / 2, width, width});
    }
    return rects;
  }

  RectF SVGStrokeBoundingBox(const SVGFragment &fragment) noexcept
  {
    if (fragment.Type != SVGFragmentType::Shape)
    {
      return UniteSVGChildren(fragment, SVGStrokeBoundingBox);
    }
    return fragment.ObjectBoundingBox ? SVGShapeStrokeBounds(fragment) : RectF {};
  }

  RectF SVGInkBounds(const SVGFragment &fragment) noexcept
  {
    if (fragment.Type != SVGFragmentType::Shape)
    {
      return UniteSVGChildren(fragment,
                              [](const SVGFragment &child)
                              {
                                auto bounds = SVGInkBounds(child);
                                bounds.Inflate(SVGOutlineReach(child));
                                return bounds;
                              });
    }
    if (!fragment.ObjectBoundingBox || !HasSVGStroke(fragment))
    {
      return fragment.ObjectBoundingBox.value_or(RectF {});
    }
    const auto &shape = fragment.Shape;
    auto bounds = *fragment.ObjectBoundingBox;
    if (shape.Stroke.NonScalingTransform)
    {
      auto path = SVGShapePath(fragment);
      path.Transform(*shape.Stroke.NonScalingTransform);
      bounds = path.FastBoundingRect();
    }
    bounds.Inflate(SVGStrokeReach(shape, fragment.GeneratingBox->Style()));
    return UniteStrokeBounds(fragment, bounds);
  }
}
