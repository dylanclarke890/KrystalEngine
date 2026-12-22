#include "Krystal.Web/Layout/FormattingContexts/SVG/SVGLayout.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGQueries.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Layout/Fragments/SVGResource.hpp"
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
#include "Krystal.Web/SVG/Elements/SVGLinearGradientElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGMarkerElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGMaskElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPatternElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRadialGradientElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSwitchElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSymbolElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"
#include "Krystal.Web/SVG/GradientAttributes.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/MarkerTypes.hpp"
#include "Krystal.Web/SVG/PatternAttributes.hpp"
#include "Krystal.Web/SVG/UrlReferences.hpp"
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
      return UniteStrokeBounds(fragment, path.StrokeBoundingRect(
                                           [&](GraphicsContext &context)
                                           {
                                             ApplySVGStroke(context, stroke, fragment.GeneratingBox->Style());
                                             context.SetLineDash({}, 0);
                                           }));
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
      return std::max(0.f, css::ToUsed<float>(style.OutlineWidth(), zoom)
                             + css::ToUsed<float>(style.OutlineOffset(), zoom));
    }

    /// @brief The union of what @p boundsOf gives for each rendered child of @p fragment, both in its user
    /// space.
    KRYS_NODISCARD RectF UniteSVGChildren(const SVGFragment &fragment, auto &&boundsOf) noexcept
    {
      auto united = RectF {};
      for (const auto &child : fragment.Children)
      {
        if (child.Type == SVGFragmentType::Hidden || !child.ObjectBoundingBox)
        {
          continue;
        }
        auto bounds = boundsOf(child);
        if (!bounds.IsNaN())
        {
          united.Unite(bounds);
        }
      }
      return united;
    }

    /// @brief A rectangle around what @p fragment paints in its parent's user space, with its outline if @p
    /// outlines has those of what's in it.
    KRYS_NODISCARD RectF SVGInkBoundsInParent(const SVGFragment &fragment, SVGInnerOutlines outlines) noexcept
    {
      auto bounds = fragment.Transform.MapRect(SVGInkBounds(fragment, outlines));
      const auto &style = fragment.GeneratingBox->Style();
      if (fragment.Type == SVGFragmentType::Hidden && css::computed::IsNonVisibleOverflow(style.OverflowX()))
      {
        // It's a marker.
        bounds.Intersect(fragment.Viewport);
      }
      if (auto reach = outlines == SVGInnerOutlines::Include ? SVGOutlineReach(fragment) : 0.f)
      {
        // It's past its clip, and in a shape's own user space or a group's parent's.
        auto outlined = SVGInkBounds(fragment, SVGInnerOutlines::Exclude);
        if (fragment.Type == SVGFragmentType::Shape)
        {
          outlined.Inflate(reach);
          outlined = fragment.Transform.MapRect(outlined);
        }
        else
        {
          outlined = fragment.Transform.MapRect(outlined);
          outlined.Inflate(reach);
        }
        bounds.Unite(outlined);
      }
      return bounds;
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

      KRYS_NODISCARD SVGFragment LayOutRoot(const ElementBox &box,
                                            const LayoutRect &contentBox) const noexcept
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
        fragment.Transform = AffineTransform(zoom, 0, 0, zoom, contentBox.X() + translation.X(),
                                             contentBox.Y() + translation.Y())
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
          case SVGFragmentType::Root: krys_unreachable();
          case SVGFragmentType::Hidden:
          {
            LayOutChildren(fragment, viewport);
            LayOutResource(fragment, element, lengths);
            break;
          }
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
            fragment.Transform =
              AffineTransform::CreateTranslation(ToSizeF(fragment.Viewport.Location())) * contentTransform;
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
          case css::computed::GeometryBox::StrokeBox:  referenceBox = SVGStrokeBoundingBox(fragment); break;
          case css::computed::GeometryBox::ViewBox:    referenceBox.SetSize(viewport); break;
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
        if (css::computed::HasMarkers(style) && element.SupportsMarkers())
        {
          auto finder = SVGMarkerData(shape.MarkerPositions, false);
          for (const auto &segment : path.PaintPath().Segments())
          {
            SVGMarkerData::UpdateFromPathSegment(finder, segment);
          }
          finder.PathIsDone();
        }
      }

      static void LayOutStroke(SVGShape &shape, const Path &path, const SVGElement &element,
                               const css::ComputedStyle &style, const svg::LengthContext &lengths) noexcept
      {
        auto &stroke = shape.Stroke;
        auto zoom = style.UsedZoomForLength();
        auto width = lengths.ValueForLength(style.StrokeWidth(), zoom);
        stroke.Width = std::isnan(width) ? 0.f : width;
        if (style.Stroke().IsNone())
        {
          return;
        }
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

      /// @brief Lays out what @p fragment, @p element's, gives those that refer to it.
      static void LayOutResource(SVGFragment &fragment, SVGElement &element,
                                 const svg::LengthContext &lengths) noexcept
      {
        if (const auto *marker = DynamicDowncast<SVGMarkerElement>(element))
        {
          LayOutMarker(fragment, *marker, lengths);
        }
        else if (auto *gradient = DynamicDowncast<SVGGradientElement>(element))
        {
          LayOutGradient(fragment, *gradient, lengths);
        }
        else if (const auto *pattern = DynamicDowncast<SVGPatternElement>(element))
        {
          LayOutPattern(fragment, *pattern, lengths);
        }
      }

      static void LayOutMarker(SVGFragment &fragment, const SVGMarkerElement &element,
                               const svg::LengthContext &lengths) noexcept
      {
        fragment.HasEmptyViewBox = element.HasEmptyViewBox();
        fragment.Viewport =
          RectF(0, 0, element.MarkerWidth().Value(lengths), element.MarkerHeight().Value(lengths));
        fragment.Transform =
          element.ViewBoxToViewTransform(fragment.Viewport.Width(), fragment.Viewport.Height());
        // Its reference point is in its content's user space, percentages of its view box, or without one of
        // its viewport.
        auto basis = element.HasValidViewBox() ? element.ViewBox().Size() : fragment.Viewport.Size();
        auto resolve = [&](const svg::Length &length, float size)
        {
          return length.IsPercentage() ? length.Fraction() * size : length.Value(lengths);
        };
        auto orient = element.OrientType();
        auto marker = SVGMarker {};
        marker.ReferencePoint = fragment.Transform.MapPoint(
          PointF(resolve(element.RefX(), basis.Width()), resolve(element.RefY(), basis.Height())));
        marker.ReversesAtStart = orient == svg::MarkerOrient::AutoStartReverse;
        if (orient != svg::MarkerOrient::Auto && orient != svg::MarkerOrient::AutoStartReverse)
        {
          marker.Angle = element.OrientAngle().Degrees();
        }
        marker.ScalesWithStroke = element.MarkerUnits() == svg::MarkerUnits::StrokeWidth;
        fragment.Resource = CreateUnique<SVGResource>(krys::move(marker));
      }

      /// @brief What resolves the lengths of a gradient or pattern: as fractions of a bounding box, or in
      /// user space with @p lengths.
      KRYS_NODISCARD static auto ResolverFor(bool isRelativeToBox, const svg::LengthContext &lengths) noexcept
      {
        return [&lengths, isRelativeToBox](const svg::Length &length)
        {
          return isRelativeToBox ? length.Fraction() : length.Value(lengths);
        };
      }

      static void LayOutGradient(SVGFragment &fragment, SVGGradientElement &element,
                                 const svg::LengthContext &lengths) noexcept
      {
        auto layOut = [&](const svg::GradientAttributes &attributes, auto &&shapeOf)
        {
          auto isRelativeToBox = attributes.GradientUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX;
          auto gradient = Gradient::Create(
            {.Shape = shapeOf(ResolverFor(isRelativeToBox, lengths)),
             .Stops = attributes.Stops(),
             .Spread = SpreadMethodOf(attributes.SpreadMethod()),
             .Interpolation = {.ColourSpace = ColourInterpolationMethod::SRGB {},
                               .AlphaPremultiplication = AlphaPremultiplication::Unpremultiplied}});
          fragment.Resource = CreateUnique<SVGResource>(
            SVGGradient {krys::move(gradient), isRelativeToBox, attributes.GradientTransform()});
        };
        if (auto *linear = DynamicDowncast<SVGLinearGradientElement>(element))
        {
          svg::LinearGradientAttributes attributes;
          linear->CollectGradientAttributes(attributes);
          layOut(attributes,
                 [&](auto &&resolve)
                 {
                   return LinearGradient {{resolve(attributes.X1()), resolve(attributes.Y1())},
                                          {resolve(attributes.X2()), resolve(attributes.Y2())}};
                 });
        }
        else if (auto *radial = DynamicDowncast<SVGRadialGradientElement>(element))
        {
          svg::RadialGradientAttributes attributes;
          radial->CollectGradientAttributes(attributes);
          layOut(attributes,
                 [&](auto &&resolve)
                 {
                   return RadialGradient {.Point0 = {resolve(attributes.Fx()), resolve(attributes.Fy())},
                                          .Point1 = {resolve(attributes.Cx()), resolve(attributes.Cy())},
                                          .StartRadius = resolve(attributes.Fr()),
                                          .EndRadius = resolve(attributes.R())};
                 });
        }
      }

      KRYS_NODISCARD static GradientSpreadMethod SpreadMethodOf(svg::SpreadMethod method) noexcept
      {
        switch (method)
        {
          case svg::SpreadMethod::Unknown:
          case svg::SpreadMethod::Pad:     return GradientSpreadMethod::Pad;
          case svg::SpreadMethod::Reflect: return GradientSpreadMethod::Reflect;
          case svg::SpreadMethod::Repeat:  return GradientSpreadMethod::Repeat;
        }
        krys_unreachable();
      }

      static void LayOutPattern(SVGFragment &fragment, const SVGPatternElement &element,
                                const svg::LengthContext &lengths) noexcept
      {
        svg::PatternAttributes attributes;
        for (const auto &pattern : element.TemplateChain())
        {
          pattern->CollectPatternAttributes(attributes);
        }
        auto pattern = SVGPattern {};
        pattern.IsTileRelativeToBox =
          attributes.PatternUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX;
        pattern.IsContentRelativeToBox =
          attributes.PatternContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX;
        auto resolve = ResolverFor(pattern.IsTileRelativeToBox, lengths);
        pattern.Tile = RectF(resolve(attributes.X()), resolve(attributes.Y()), resolve(attributes.Width()),
                             resolve(attributes.Height()));
        if (attributes.HasViewBox())
        {
          pattern.ViewBox = attributes.ViewBox();
        }
        pattern.PreserveAspectRatio = attributes.PreserveAspectRatio();
        pattern.Transform = attributes.PatternTransform();
        fragment.Resource = CreateUnique<SVGResource>(krys::move(pattern));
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

    /// @brief Finds what the SVG elements of a document refer to, once they're all laid out.
    /// @see https://svgwg.org/svg2-draft/linking.html#processingURL
    class SVGReferenceFinder
    {
    private:
      const BoxTree &_tree;

      /// @brief The fragments elements can refer to, by the elements that generated them.
      HashMap<const Element *, const SVGFragment *> _resources;

    public:
      explicit SVGReferenceFinder(const BoxTree &tree) noexcept : _tree(tree)
      {
      }

      void FindReferences(const List<Ref<SVGRootFragment>> &roots) noexcept
      {
        for (const auto &root : roots)
        {
          AddResources(root->Content);
        }
        if (_resources.empty())
        {
          return;
        }
        for (const auto &root : roots)
        {
          FindReferences(root->Content);
        }
        RemoveCircularReferences();
      }

    private:
      void AddResources(const SVGFragment &fragment) noexcept
      {
        if (fragment.Resource)
        {
          _resources.insert_or_assign(_tree.GeneratingElement(*fragment.GeneratingBox), &fragment);
        }
        for (const auto &child : fragment.Children)
        {
          AddResources(child);
        }
      }

      /// @brief The fragment that gives a @p TResource (or one of them) to those that refer to @p url from
      /// @p element, or null if nothing there does.
      template <typename... TResource>
      KRYS_NODISCARD const SVGFragment *Find(const Maybe<css::computed::Url> &url,
                                             const Element &element) const noexcept
      {
        if (!url)
        {
          return nullptr;
        }
        auto target = svg::TargetElement(*url, element.TreeScopeForSVGReferences());
        auto it = _resources.find(target.Element.get());
        return it != _resources.end() && (HoldsAlternative<TResource>(it->second->Resource->Value) || ...)
                 ? it->second
                 : nullptr;
      }

      void FindReferences(SVGFragment &fragment) noexcept
      {
        const auto &element = *_tree.GeneratingElement(*fragment.GeneratingBox);
        if (fragment.Type == SVGFragmentType::Shape)
        {
          const auto &style = fragment.GeneratingBox->Style();
          auto references = SVGReferences {};
          references.Fill = Find<SVGGradient, SVGPattern>(style.Fill().TryAnyUrl(), element);
          references.Stroke = Find<SVGGradient, SVGPattern>(style.Stroke().TryAnyUrl(), element);
          if (!fragment.Shape.MarkerPositions.empty())
          {
            references.MarkerStart = Find<SVGMarker>(style.MarkerStart().TryUrl(), element);
            references.MarkerMid = Find<SVGMarker>(style.MarkerMid().TryUrl(), element);
            references.MarkerEnd = Find<SVGMarker>(style.MarkerEnd().TryUrl(), element);
          }
          if (references != SVGReferences {})
          {
            fragment.References = CreateUnique<SVGReferences>(references);
          }
        }
        else if (auto *pattern =
                   fragment.Resource ? std::get_if<SVGPattern>(&fragment.Resource->Value) : nullptr)
        {
          FindPatternContent(*pattern, Downcast<SVGPatternElement>(Downcast<SVGElement>(element)));
        }
        for (auto &child : fragment.Children)
        {
          FindReferences(child);
        }
      }

      void FindPatternContent(SVGPattern &pattern, const SVGPatternElement &element) const noexcept
      {
        for (const auto &source : element.TemplateChain())
        {
          if (source->HasContent())
          {
            auto it = _resources.find(source.get());
            pattern.Content = it != _resources.end() ? it->second : nullptr;
            return;
          }
        }
      }

      /// @brief Calls @p visit with each reference that drawing what's in @p fragment follows.
      static void ForEachReference(const SVGFragment &fragment, auto &&visit) noexcept
      {
        if (auto *references = fragment.References.get())
        {
          for (auto *reference : {&references->Fill, &references->Stroke, &references->MarkerStart,
                                  &references->MarkerMid, &references->MarkerEnd})
          {
            if (*reference)
            {
              visit(*reference);
            }
          }
        }
        for (const auto &child : fragment.Children)
        {
          if (child.Type != SVGFragmentType::Hidden)
          {
            ForEachReference(child, visit);
          }
        }
      }

      /// @brief Whether drawing @p fragment, whose resource is used, draws what's in @p target. The ones in
      /// @p visited don't, so far as is known.
      KRYS_NODISCARD static bool Draws(const SVGFragment &fragment, const SVGFragment &target,
                                       HashSet<const SVGFragment *> &visited) noexcept
      {
        if (&fragment == &target)
        {
          return true;
        }
        if (!visited.insert(&fragment).second)
        {
          return false;
        }
        const auto *pattern = std::get_if<SVGPattern>(&fragment.Resource->Value);
        auto draws = pattern && pattern->Content && Draws(*pattern->Content, target, visited);
        ForEachReference(fragment, [&](const SVGFragment *reference)
                         { draws = draws || Draws(*reference, target, visited); });
        return draws;
      }

      /// @brief Removes the references that lead back to themselves, which are invalid.
      /// @see https://svgwg.org/svg2-draft/linking.html#TermInvalidReference
      void RemoveCircularReferences() const noexcept
      {
        List<const SVGFragment **> circular;
        for (const auto &[element, resource] : _resources)
        {
          ForEachReference(*resource,
                           [&](const SVGFragment *&reference)
                           {
                             HashSet<const SVGFragment *> visited;
                             if (Draws(*reference, *resource, visited))
                             {
                               circular.push_back(&reference);
                             }
                           });
        }
        for (auto *reference : circular)
        {
          *reference = nullptr;
        }
      }
    };

    /// @brief Lays out the content of the outermost `<svg>`s in @p fragment, adding it to @p roots.
    void LayOutSVGRoots(BoxFragment &fragment, const BoxTree &tree,
                        List<Ref<SVGRootFragment>> &roots) noexcept
    {
      const auto &box = *fragment.GeneratingBox;
      if (box.IsReplacedBox())
      {
        if (const auto *element = tree.GeneratingElement(box); element && Is<SVGElement>(*element))
        {
          fragment.SVG = roots.emplace_back(CreateRef<SVGRootFragment>(
            SVGLayout(tree).LayOutRoot(Downcast<ElementBox>(box), fragment.ContentBoxRect)));
        }
        return;
      }
      for (auto &child : fragment.Children)
      {
        LayOutSVGRoots(child, tree, roots);
      }
    }
  }

  Maybe<SVGFragmentType> SVGFragmentTypeOf(const SVGElement &element, css::computed::Display display) noexcept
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
    List<Ref<SVGRootFragment>> roots;
    LayOutSVGRoots(fragment, tree, roots);
    SVGReferenceFinder(tree).FindReferences(roots);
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

  List<SVGPlacedMarker> SVGMarkersOf(const SVGFragment &fragment) noexcept
  {
    List<SVGPlacedMarker> markers;
    if (!fragment.References)
    {
      return markers;
    }
    const auto &references = *fragment.References;
    for (const auto &position : fragment.Shape.MarkerPositions)
    {
      const auto *marker = position.Type == StartMarker ? references.MarkerStart
                           : position.Type == MidMarker ? references.MarkerMid
                                                        : references.MarkerEnd;
      if (!marker || marker->Viewport.IsEmpty() || marker->HasEmptyViewBox)
      {
        continue;
      }
      const auto &placing = std::get<SVGMarker>(marker->Resource->Value);
      auto &placed = markers.emplace_back(marker);
      placed.Transform.Translate(ToSizeF(position.Origin));
      placed.Transform.Rotate(placing.Angle.value_or(
        position.Type == StartMarker && placing.ReversesAtStart ? position.Angle - 180 : position.Angle));
      if (placing.ScalesWithStroke)
      {
        placed.Transform.Scale(fragment.Shape.Stroke.Width);
      }
      placed.Transform.Translate(-ToSizeF(placing.ReferencePoint));
    }
    return markers;
  }

  RectF SVGStrokeBoundingBox(const SVGFragment &fragment) noexcept
  {
    if (fragment.Type != SVGFragmentType::Shape)
    {
      return UniteSVGChildren(fragment, [](const SVGFragment &child)
                              { return child.Transform.MapRect(SVGStrokeBoundingBox(child)); });
    }
    return fragment.ObjectBoundingBox ? SVGShapeStrokeBounds(fragment) : RectF {};
  }

  RectF SVGInkBounds(const SVGFragment &fragment, SVGInnerOutlines outlines) noexcept
  {
    if (fragment.Type != SVGFragmentType::Shape)
    {
      return UniteSVGChildren(fragment, [&](const SVGFragment &child)
                              { return SVGInkBoundsInParent(child, outlines); });
    }
    if (!fragment.ObjectBoundingBox)
    {
      return {};
    }
    const auto &shape = fragment.Shape;
    auto bounds = *fragment.ObjectBoundingBox;
    if (HasSVGStroke(fragment))
    {
      if (shape.Stroke.NonScalingTransform)
      {
        auto path = SVGShapePath(fragment);
        path.Transform(*shape.Stroke.NonScalingTransform);
        bounds = path.FastBoundingRect();
      }
      bounds.Inflate(SVGStrokeReach(shape, fragment.GeneratingBox->Style()));
      bounds = UniteStrokeBounds(fragment, bounds);
    }
    for (const auto &[marker, transform] : SVGMarkersOf(fragment))
    {
      if (auto placed = transform.MapRect(SVGInkBoundsInParent(*marker, outlines)); !placed.IsNaN())
      {
        bounds.Unite(placed);
      }
    }
    return bounds;
  }
}
