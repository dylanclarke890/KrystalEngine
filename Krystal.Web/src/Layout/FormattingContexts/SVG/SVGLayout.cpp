#include "Krystal.Web/Layout/FormattingContexts/SVG/SVGLayout.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Images/Used/ObjectFit.hpp"
#include "Krystal.Web/CSS/Shapes/PathComputation.hpp"
#include "Krystal.Web/CSS/Shapes/WindRuleComputation.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGQueries.hpp"
#include "Krystal.Web/CSS/Transforms/TransformResolver.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Layout/Fragments/SVGResource.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutDescendantIterator.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Rendering/SVG/SVGPathData.hpp"
#include "Krystal.Web/Rendering/SVG/SVGSubpathData.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGCircleElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGClipPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGDefsElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEImageElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGImageElement.hpp"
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
#include "Krystal.Web/SVG/Graphics/Filters/SVGFilterPrimitives.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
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
        if (child.Type == SVGFragmentType::Hidden)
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

    /// @brief @p bounds, of what @p fragment paints, less what its clip path and masks cut off.
    /// @see https://drafts.csswg.org/css-masking-1/#placement
    KRYS_NODISCARD RectF ClipSVGInkBounds(const SVGFragment &fragment, RectF bounds) noexcept
    {
      if (fragment.ClipShape)
      {
        bounds.Intersect(fragment.ClipShape->Path.BoundingRect());
      }
      if (!fragment.References)
      {
        return bounds;
      }
      const auto &[clipPath, masks, filters] = fragment.References->Effects;
      auto box = fragment.ObjectBoundingBox.value_or(RectF {});
      if (clipPath && HasSVGEffectIn(*clipPath, box))
      {
        auto clip = RectF {};
        for (const auto &[shape, use] : SVGClippingShapesOf(*clipPath))
        {
          auto transform = use ? use->Transform * shape->Transform : shape->Transform;
          clip.Unite(transform.MapRect(*shape->ObjectBoundingBox));
        }
        bounds.Intersect(SVGContentTransformIn(*clipPath, box).MapRect(clip));
      }
      if (std::ranges::all_of(masks,
                              [&](const SVGFragment *mask) { return mask && HasSVGEffectIn(*mask, box); })
          && !masks.empty())
      {
        auto shown = RectF {};
        for (const auto *mask : masks)
        {
          shown.Unite(SVGMaskRegion(*mask, box));
        }
        bounds.Intersect(shown);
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
        LayOutPlaced(fragment, contentTransform);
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
        LayOutChildren(fragment, ViewportSizeIn(fragment, svg));
        return svg.ViewBoxToViewTransform(fragment.Viewport.Width(), fragment.Viewport.Height());
      }

      /// @brief What percentages in @p svg, whose viewport is @p fragment's, are of: its view box, or without
      /// one its viewport.
      /// @see https://svgwg.org/svg2-draft/coords.html#Units
      KRYS_NODISCARD static SizeF ViewportSizeIn(const SVGFragment &fragment,
                                                 const SVGSvgElement &svg) noexcept
      {
        auto viewBox = svg.CurrentViewBoxRect();
        return viewBox.IsEmpty() ? fragment.Viewport.Size() : viewBox.Size();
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
        fragment.NearestViewport = viewport;
        switch (fragment.Type)
        {
          case SVGFragmentType::Root: krys_unreachable();
          case SVGFragmentType::Hidden:
          {
            LayOutChildren(fragment, viewport);
            LayOutResource(fragment, element, viewport);
            break;
          }
          case SVGFragmentType::Container:
          case SVGFragmentType::Use:
          {
            LayOutChildren(fragment, viewport);
            // What a `<use>` shows is moved by its x and y, inside its transform.
            // @see https://svgwg.org/svg2-draft/struct.html#UseLayout
            fragment.Transform = LocalTransform(fragment, element);
            if (StandsForUse(element))
            {
              auto offset = PositionOf(box.Style(), lengths);
              fragment.Transform.Translate(offset.X(), offset.Y());
            }
            break;
          }
          case SVGFragmentType::Viewport:
          {
            const auto &svg = Downcast<SVGSvgElement>(element);
            fragment.HasEmptyViewBox = svg.HasEmptyViewBox();
            // The sizes a `<use>` has replace those of the `<svg>` or `<symbol>` it shows.
            // @see https://svgwg.org/svg2-draft/struct.html#UseElement
            const auto &parent = box.Parent();
            const auto &style = box.Style();
            const auto *parentElement = DynamicDowncast<SVGElement>(_tree.GeneratingElement(parent));
            auto isUsed = parentElement && StandsForUse(*parentElement);
            const auto &width =
              isUsed && parent.Style().Width().IsSpecified() ? parent.Style().Width() : style.Width();
            const auto &height =
              isUsed && parent.Style().Height().IsSpecified() ? parent.Style().Height() : style.Height();
            fragment.Viewport = {PositionOf(style, lengths),
                                 SizeOf(width, height, style.UsedZoomForLength(), lengths, {}, viewport)};
            auto contentTransform = LayOutViewportContent(fragment, svg);
            fragment.Transform =
              AffineTransform::CreateTranslation(ToSizeF(fragment.Viewport.Location())) * contentTransform;
            break;
          }
          case SVGFragmentType::Shape:
          {
            LayOutShape(fragment, element, lengths);
            fragment.Transform = LocalTransform(fragment, element);
            break;
          }
          case SVGFragmentType::Image:
          {
            LayOutImage(fragment, Downcast<SVGImageElement>(element), lengths);
            fragment.Transform = LocalTransform(fragment, element);
            break;
          }
        }
        return fragment;
      }

      /// @brief Whether @p element is a `<use>`, or the `<g>` that stands for one inside another's shadow
      /// tree, holding what it shows.
      KRYS_NODISCARD static bool StandsForUse(const SVGElement &element) noexcept
      {
        if (Is<SVGUseElement>(element))
        {
          return true;
        }
        const auto *original =
          element.IsInShadowTree() && Is<SVGGElement>(element) ? element.CorrespondingElement() : nullptr;
        return original && Is<SVGUseElement>(*original);
      }

      /// @brief The transform its transform properties and attribute give @p fragment, whose bounds are laid
      /// out.
      KRYS_NODISCARD static AffineTransform LocalTransform(const SVGFragment &fragment,
                                                           const SVGElement &element) noexcept
      {
        const auto &style = fragment.GeneratingBox->Style();
        auto data = TransformOperationData(
          ReferenceBoxOf(fragment, css::computed::ToGeometryBox(style.TransformBox())), null, true);
        data.Zoom = style.UsedZoomForLength();
        return Downcast<SVGGraphicsElement>(element).AnimatedLocalTransform(style, data);
      }

      /// @brief The @p box of @p fragment, in its user space.
      /// @see https://drafts.csswg.org/css-box-4/#typedef-geometry-box
      KRYS_NODISCARD static RectF ReferenceBoxOf(const SVGFragment &fragment,
                                                 css::computed::GeometryBox box) noexcept
      {
        switch (box)
        {
          case css::computed::GeometryBox::ContentBox:
          case css::computed::GeometryBox::PaddingBox:
          case css::computed::GeometryBox::FillBox:    return fragment.ObjectBoundingBox.value_or(RectF {});
          case css::computed::GeometryBox::BoxMissing:
          case css::computed::GeometryBox::BorderBox:
          case css::computed::GeometryBox::MarginBox:
          case css::computed::GeometryBox::StrokeBox:  return SVGStrokeBoundingBox(fragment);
          case css::computed::GeometryBox::ViewBox:    return {{}, fragment.NearestViewport};
        }
        krys_unreachable();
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

      /// @brief Where the `x` and `y` of @p style put what it's the style of.
      KRYS_NODISCARD static PointF PositionOf(const css::ComputedStyle &style,
                                              const svg::LengthContext &lengths) noexcept
      {
        auto zoom = style.UsedZoomForLength();
        return {lengths.ValueForLength(style.X(), zoom, svg::LengthDirection::Horizontal),
                lengths.ValueForLength(style.Y(), zoom, svg::LengthDirection::Vertical)};
      }

      /// @brief How large @p width and @p height make an `<svg>` in another, an `<image>` or a
      /// `<foreignObject>`: what isn't given is @p natural's, or else @p automatic's.
      /// @see https://svgwg.org/svg2-draft/geometry.html#Sizing
      KRYS_NODISCARD static SizeF SizeOf(const css::computed::PreferredSize &width,
                                         const css::computed::PreferredSize &height, css::ZoomFactor zoom,
                                         const svg::LengthContext &lengths,
                                         const ImageNaturalDimensions &natural, SizeF automatic) noexcept
      {
        // The sizing keywords are all as `auto` is.
        auto given = [&](const css::computed::PreferredSize &size, svg::LengthDirection direction)
        {
          return size.IsSpecified() ? Maybe<float>(lengths.ValueForLength(size, zoom, direction)) : null;
        };
        return natural.SizeFor(given(width, svg::LengthDirection::Horizontal),
                               given(height, svg::LengthDirection::Vertical), automatic);
      }

      /// @see https://svgwg.org/svg2-draft/embedded.html#Placement
      static void LayOutImage(SVGFragment &fragment, const SVGImageElement &element,
                              const svg::LengthContext &lengths) noexcept
      {
        const auto &style = fragment.GeneratingBox->Style();
        const auto *resource = element.GetCachedImage();
        auto hasFailed = resource && resource->ErrorOccurred();
        auto hasLoaded = resource && resource->HasImage() && !hasFailed;
        // If it failed, it's the broken image icon, but only as large as it's told to be.
        auto image = hasLoaded || hasFailed ? ShareRefPtr(resource->GetImage()) : RefPtr<Image> {};
        auto url = element.NodeDocument().CompleteUrl(element.ImageSourceUrl().value_or(DOMString {}));
        auto natural = image ? NaturalDimensionsOf(*image, style, url) : ImageNaturalDimensions {};
        fragment.Viewport = {PositionOf(style, lengths),
                             SizeOf(style.Width(), style.Height(), style.UsedZoomForLength(), lengths,
                                    hasLoaded ? natural : ImageNaturalDimensions {},
                                    hasLoaded ? SizeF(300, 150) : SizeF {})};
        if (fragment.Viewport.IsEmpty())
        {
          return;
        }
        fragment.ObjectBoundingBox = fragment.Viewport;
        if (!image || image->IsNull())
        {
          return;
        }
        auto *svgImage = DynamicDowncast<SVGImage>(*image);
        auto ratio = svgImage ? svgImage->ViewBoxFor(url).Size() : natural.Ratio;
        fragment.Image = CreateUnique<SVGPlacedImage>(
          PlaceSVGImage(ShareRef(*image), ratio, css::used::ObjectFitRect(style, fragment.Viewport, natural),
                        element.PreserveAspectRatio(), krys::move(url)));
      }

      /// @brief The natural dimensions of @p image as @p style turns it, showing the view that @p url's
      /// fragment names if it's an SVG image.
      KRYS_NODISCARD static ImageNaturalDimensions
        NaturalDimensionsOf(Image &image, const css::ComputedStyle &style, const net::Url &url) noexcept
      {
        if (auto *svgImage = DynamicDowncast<SVGImage>(image))
        {
          return svgImage->NaturalDimensionsFor(url);
        }
        auto size = image.Size(css::ToPlatform<css::computed::ImageOrientation> {}(style.ImageOrientation()));
        return {.Width = size.Width(), .Height = size.Height(), .Ratio = size};
      }

      /// @brief Lays out what @p fragment, @p element's, gives those that refer to it.
      static void LayOutResource(SVGFragment &fragment, SVGElement &element, SizeF viewport) noexcept
      {
        auto lengths = svg::LengthContext(&element, viewport);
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
        else if (const auto *clipPath = DynamicDowncast<SVGClipPathElement>(element))
        {
          fragment.Transform = LocalTransform(fragment, element);
          fragment.Resource = CreateUnique<SVGResource>(
            SVGClipPath {.IsContentRelativeToBox =
                           clipPath->ClipPathUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX});
        }
        else if (const auto *mask = DynamicDowncast<SVGMaskElement>(element))
        {
          LayOutMask(fragment, *mask, lengths);
        }
        else if (const auto *filter = DynamicDowncast<SVGFilterElement>(element))
        {
          LayOutFilter(fragment, *filter);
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

      /// @brief What resolves the lengths of a gradient, pattern or mask: as fractions of a bounding box, or
      /// in user space with @p lengths.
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

      static void LayOutMask(SVGFragment &fragment, const SVGMaskElement &element,
                             const svg::LengthContext &lengths) noexcept
      {
        auto mask = SVGMask {};
        mask.IsRegionRelativeToBox = element.MaskUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX;
        mask.IsContentRelativeToBox =
          element.MaskContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX;
        auto resolve = ResolverFor(mask.IsRegionRelativeToBox, lengths);
        mask.Region = RectF(resolve(element.X()), resolve(element.Y()), resolve(element.Width()),
                            resolve(element.Height()));
        fragment.Resource = CreateUnique<SVGResource>(mask);
      }

      /// @brief The rectangle the `x`, `y`, `width` and `height` of @p element, a filter or its primitive,
      /// give in @p units.
      template <typename T>
      KRYS_NODISCARD static SVGRelativeRect RelativeRectOf(const T &element,
                                                           SVGUnitTypes::SVGUnitType units) noexcept
      {
        auto isRelativeToBox = units == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX;
        auto lengthsOnly = svg::LengthContext(&element, SizeF());
        auto wholes = svg::LengthContext(&element, SizeF(1, 1));
        // In a box's units, everything's a fraction of it.
        auto lengthOf = [&](const svg::Length &length)
        {
          return isRelativeToBox ? 0.f : length.Value(lengthsOnly);
        };
        auto fractionOf = [&](const svg::Length &length)
        {
          return length.IsPercentage() ? length.Fraction() : length.Value(wholes) - lengthOf(length);
        };
        return {isRelativeToBox,
                {lengthOf(element.X()), lengthOf(element.Y()), lengthOf(element.Width()),
                 lengthOf(element.Height())},
                {fractionOf(element.X()), fractionOf(element.Y()), fractionOf(element.Width()),
                 fractionOf(element.Height())}};
      }

      static void LayOutFilter(SVGFragment &fragment, const SVGFilterElement &element) noexcept
      {
        auto filter = SVGFilter {.Region = RelativeRectOf(element, element.FilterUnits())};
        auto index = uint32 {0};
        filter.Graph = BuildFilterPrimitiveGraph(
          element,
          [&](const SVGFilterPrimitiveStandardAttributes &child, const FilterPrimitive &primitive)
          {
            if (auto given = child.EffectGeometryFlags(); !given.empty())
            {
              filter.Subregions.push_back({index, RelativeRectOf(child, element.PrimitiveUnits()), given});
            }
            if (HoldsAlternative<FilterPrimitive::Image>(primitive.Value))
            {
              const auto &image = Downcast<SVGFEImageElement>(child);
              filter.Images.push_back(
                {index, image.LoadedImage(), image.NodeDocument().CompleteUrl(image.Href())});
            }
            ++index;
          });
        fragment.Resource = CreateUnique<SVGResource>(krys::move(filter));
      }

      /// @brief Lays out what in @p fragment needs its place in the outermost `<svg>`, to whose user space
      /// @p transform takes its own: strokes that don't scale, and the clip shapes, which can be laid out in
      /// the box around those.
      static void LayOutPlaced(SVGFragment &fragment, const AffineTransform &transform) noexcept
      {
        const auto &style = fragment.GeneratingBox->Style();
        if (fragment.Type == SVGFragmentType::Shape
            && style.VectorEffect() == css::computed::VectorEffect::NonScalingStroke)
        {
          // @see https://svgwg.org/svg2-draft/coords.html#VectorEffects
          fragment.Shape.Stroke.NonScalingTransform = transform;
        }
        for (auto &child : fragment.Children)
        {
          LayOutPlaced(child, transform * child.Transform);
        }
        // The outermost `<svg>`'s is its box's, and a `<clipPath>`'s is laid out in the box of what it clips.
        const auto &clipPath = style.ClipPath();
        if (fragment.Type == SVGFragmentType::Root || clipPath.IsNone() || clipPath.IsReference()
            || (fragment.Resource && HoldsAlternative<SVGClipPath>(fragment.Resource->Value)))
        {
          return;
        }
        auto box = clipPath.IsBasicShape() ? clipPath.TryBasicShape()->ReferenceBox()
                                           : clipPath.TryBox()->ReferenceBox();
        fragment.ClipShape =
          CreateUnique<SVGClipShape>(*SVGClipShapeIn(style, ReferenceBoxOf(fragment, box)));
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
        for (const auto &root : roots)
        {
          FindReferences(root->Content);
        }
        FindFilteredElements(roots);
        RemoveCircularReferences();
      }

      /// @brief What the effects of the boxes outside the outermost `<svg>`s, and of those, refer to, or null
      /// if that's nothing.
      KRYS_NODISCARD RefPtr<const SVGBoxEffects> FindBoxEffects() const noexcept
      {
        RefPtr<SVGBoxEffects> found;
        if (_resources.empty())
        {
          return found;
        }
        for (const auto &box : DescendantsOfType<Box>(_tree.Root()))
        {
          const auto *element = _tree.GeneratingElement(box);
          auto effects =
            FindEffects(box.Style(), element ? element->TreeScopeForSVGReferences() : _tree.GetDocument());
          if (effects != SVGEffects {})
          {
            if (!found)
            {
              found = CreateRef<SVGBoxEffects>();
            }
            found->ByBox.insert_or_assign(&box, krys::move(effects));
          }
        }
        return found;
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

      /// @brief The fragment that gives a @p TResource (or one of them) to those that refer to @p url in @p
      /// treeScope, or null if nothing there does.
      template <typename... TResource>
      KRYS_NODISCARD const SVGFragment *Find(const Maybe<css::computed::Url> &url,
                                             const DocumentOrShadowRoot &treeScope) const noexcept
      {
        if (!url)
        {
          return nullptr;
        }
        auto target = svg::TargetElement(*url, treeScope);
        auto it = _resources.find(target.Element.get());
        return it != _resources.end() && (HoldsAlternative<TResource>(it->second->Resource->Value) || ...)
                 ? it->second
                 : nullptr;
      }

      /// @brief What the effects of a box with @p style refer to in @p treeScope.
      KRYS_NODISCARD SVGEffects FindEffects(const css::ComputedStyle &style,
                                            const DocumentOrShadowRoot &treeScope) const noexcept
      {
        auto effects = SVGEffects {};
        if (auto reference = style.ClipPath().TryReference())
        {
          effects.ClipPath = Find<SVGClipPath>(reference->Url(), treeScope);
        }
        auto refersToElement = false;
        for (const auto &layer : style.MaskLayers().UsedValues())
        {
          auto image = layer.GetImage().TryStyleImage();
          auto url = image ? image->Url() : css::computed::Url {};
          refersToElement |= !svg::FragmentIdentifier(url, _tree.GetDocument()).View().empty();
          effects.Masks.push_back(Find<SVGMask>(url, treeScope));
        }
        if (!refersToElement)
        {
          effects.Masks.clear();
        }
        for (const auto &value : style.Filter())
        {
          if (const auto *reference = value.Reference())
          {
            effects.Filters.push_back(Find<SVGFilter>(reference->Url, treeScope));
          }
        }
        return effects;
      }

      void FindReferences(SVGFragment &fragment) noexcept
      {
        const auto &element = *_tree.GeneratingElement(*fragment.GeneratingBox);
        const auto &treeScope = element.TreeScopeForSVGReferences();
        const auto &style = fragment.GeneratingBox->Style();
        auto references = SVGReferences {};
        if (fragment.Type != SVGFragmentType::Root)
        {
          // The outermost `<svg>`'s are its box's.
          references.Effects = FindEffects(style, treeScope);
        }
        if (fragment.Type == SVGFragmentType::Shape)
        {
          references.Fill = Find<SVGGradient, SVGPattern>(style.Fill().TryAnyUrl(), treeScope);
          references.Stroke = Find<SVGGradient, SVGPattern>(style.Stroke().TryAnyUrl(), treeScope);
          if (!fragment.Shape.MarkerPositions.empty())
          {
            references.MarkerStart = Find<SVGMarker>(style.MarkerStart().TryUrl(), treeScope);
            references.MarkerMid = Find<SVGMarker>(style.MarkerMid().TryUrl(), treeScope);
            references.MarkerEnd = Find<SVGMarker>(style.MarkerEnd().TryUrl(), treeScope);
          }
        }
        if (references != SVGReferences {})
        {
          fragment.References = CreateUnique<SVGReferences>(krys::move(references));
        }
        if (auto *pattern = fragment.Resource ? std::get_if<SVGPattern>(&fragment.Resource->Value) : nullptr)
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

      /// @brief Finds the elements that the `<feImage>`s in @p roots draw. Those are any that are painted,
      /// not only ones that others refer to.
      void FindFilteredElements(const List<Ref<SVGRootFragment>> &roots) const noexcept
      {
        for (const auto &[element, resource] : _resources)
        {
          auto *filter = std::get_if<SVGFilter>(&resource->Resource->Value);
          if (!filter || filter->Images.empty())
          {
            continue;
          }
          auto image = filter->Images.begin();
          for (const auto *child = element->FirstChild(); child && image != filter->Images.end();
               child = child->NextSibling())
          {
            const auto *svgChild = DynamicDowncast<SVGElement>(*child);
            const auto *imageElement = svgChild ? DynamicDowncast<SVGFEImageElement>(*svgChild) : nullptr;
            if (!imageElement)
            {
              continue;
            }
            if (auto drawn = imageElement->ReferencedElement())
            {
              for (const auto &root : roots)
              {
                image->Element = image->Element ? image->Element : FindPainted(root->Content, *drawn);
              }
            }
            ++image;
          }
        }
      }

      /// @brief The fragment that @p element generated in @p fragment, if it's painted as part of what it's
      /// in, or null.
      KRYS_NODISCARD const SVGFragment *FindPainted(const SVGFragment &fragment,
                                                    const SVGElement &element) const noexcept
      {
        for (const auto &child : fragment.Children)
        {
          if (_tree.GeneratingElement(*child.GeneratingBox) == &element)
          {
            return child.Type != SVGFragmentType::Hidden ? &child : nullptr;
          }
          if (const auto *found = FindPainted(child, element))
          {
            return found;
          }
        }
        return nullptr;
      }

      /// @brief Calls @p visit with each reference that drawing what's in @p fragment follows.
      static void ForEachReference(const SVGFragment &fragment, auto &&visit) noexcept
      {
        if (auto *filter = fragment.Resource ? std::get_if<SVGFilter>(&fragment.Resource->Value) : nullptr)
        {
          for (auto &image : filter->Images)
          {
            if (image.Element)
            {
              visit(image.Element);
            }
          }
        }
        if (auto *references = fragment.References.get())
        {
          for (auto *reference : {&references->Effects.ClipPath, &references->Fill, &references->Stroke,
                                  &references->MarkerStart, &references->MarkerMid, &references->MarkerEnd})
          {
            if (*reference)
            {
              visit(*reference);
            }
          }
          for (auto *effects : {&references->Effects.Masks, &references->Effects.Filters})
          {
            for (auto &reference : *effects)
            {
              if (reference)
              {
                visit(reference);
              }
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

      /// @brief Whether drawing @p fragment, or what its resource draws, draws what's in @p target. The ones
      /// in @p visited don't, so far as is known.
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
        const auto *pattern =
          fragment.Resource ? std::get_if<SVGPattern>(&fragment.Resource->Value) : nullptr;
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
        auto find = [&](const SVGFragment &fragment)
        {
          ForEachReference(fragment,
                           [&](const SVGFragment *&reference)
                           {
                             HashSet<const SVGFragment *> visited;
                             if (Draws(*reference, fragment, visited))
                             {
                               circular.push_back(&reference);
                             }
                           });
        };
        for (const auto &[element, resource] : _resources)
        {
          find(*resource);
          if (const auto *filter = std::get_if<SVGFilter>(&resource->Resource->Value))
          {
            for (const auto &image : filter->Images)
            {
              if (image.Element)
              {
                find(*image.Element);
              }
            }
          }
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
    if (Is<SVGAElement>(element) || Is<SVGSwitchElement>(element))
    {
      return SVGFragmentType::Container;
    }
    if (Is<SVGUseElement>(element))
    {
      return SVGFragmentType::Use;
    }
    if (Is<SVGSvgElement>(element))
    {
      return SVGFragmentType::Viewport;
    }
    if (Is<SVGGeometryElement>(element))
    {
      return SVGFragmentType::Shape;
    }
    if (Is<SVGImageElement>(element))
    {
      return SVGFragmentType::Image;
    }
    if (Is<SVGDefsElement>(element) || Is<SVGSymbolElement>(element) || Is<SVGClipPathElement>(element)
        || Is<SVGMaskElement>(element) || Is<SVGPatternElement>(element) || Is<SVGMarkerElement>(element)
        || Is<SVGGradientElement>(element) || Is<SVGFilterElement>(element))
    {
      return SVGFragmentType::Hidden;
    }
    // FIXME: Foreign objects and text.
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
    auto finder = SVGReferenceFinder(tree);
    finder.FindReferences(roots);
    fragment.BoxEffects = finder.FindBoxEffects();
  }

  SVGPlacedImage PlaceSVGImage(Ref<Image> image, SizeF ratio, const RectF &area,
                               const svg::PreserveAspectRatio &preserveAspectRatio, net::Url url) noexcept
  {
    auto isSVG = image->IsSVGImage();
    auto placed = SVGPlacedImage {.Image = krys::move(image),
                                  .Rect = area,
                                  .ContainerSize = area.Size(),
                                  .PreserveAspectRatio = preserveAspectRatio,
                                  .Url = krys::move(url)};
    if (ratio.IsEmpty())
    {
      return placed;
    }
    // An SVG image shows what's around its view box too, in what that leaves of the area.
    auto covers = preserveAspectRatio.Align() != svg::Alignment::None
                  && preserveAspectRatio.MeetOrSlice() == svg::MeetOrSlice::Slice;
    if (!isSVG || covers)
    {
      auto whole = RectF {{}, ratio};
      placed.Rect = preserveAspectRatio.ViewBoxTransform(whole, area.Size()).MapRect(whole);
      placed.Rect.MoveBy(area.Location());
    }
    // It's laid out in whole pixels, which would distort a small one.
    auto &size = placed.ContainerSize;
    size = placed.Rect.Size();
    auto whole = SizeF(RoundedSizeI(size));
    if (whole.IsEmpty()
        || std::abs(whole.Width() * size.Height() / (whole.Height() * size.Width()) - 1) > 0.01f)
    {
      size.Scale(100 / std::min(size.Width(), size.Height()));
    }
    return placed;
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

  List<SVGClippingShape> SVGClippingShapesOf(const SVGFragment &clipPath) noexcept
  {
    List<SVGClippingShape> shapes;
    for (const auto &child : clipPath.Children)
    {
      const auto *use = child.Type == SVGFragmentType::Use ? &child : nullptr;
      const auto *shape = use ? (use->Children.empty() ? nullptr : &use->Children.front()) : &child;
      if (shape && shape->Type == SVGFragmentType::Shape && IsSVGShapePainted(*shape))
      {
        shapes.push_back({shape, use});
      }
    }
    return shapes;
  }

  Maybe<SVGClipShape> SVGClipShapeIn(const css::ComputedStyle &style, const RectF &box) noexcept
  {
    if (auto basicShape = style.ClipPath().TryBasicShape())
    {
      return SVGClipShape {css::ComputePath(basicShape->GetShape(), box, style.UsedZoomForLength()),
                           css::ComputeWindRule(basicShape->GetShape())};
    }
    if (style.ClipPath().IsBox())
    {
      auto shape = SVGClipShape {};
      shape.Path.AddRect(box);
      return shape;
    }
    return null;
  }

  bool HasSVGEffectIn(const SVGFragment &resource, const RectF &box) noexcept
  {
    auto usesBox = krys::SwitchOn(
      resource.Resource->Value, [](const SVGClipPath &clipPath) { return clipPath.IsContentRelativeToBox; },
      [](const SVGMask &mask) { return mask.IsRegionRelativeToBox || mask.IsContentRelativeToBox; },
      [](const SVGFilter &filter)
      {
        return filter.Region.IsRelativeToBox
               || (filter.Graph
                   && filter.Graph->PrimitiveUnits == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
      },
      [](const auto &) { return false; });
    return !usesBox || !box.IsEmpty();
  }

  AffineTransform SVGContentTransformIn(const SVGFragment &resource, const RectF &box) noexcept
  {
    const auto *mask = std::get_if<SVGMask>(&resource.Resource->Value);
    auto transform = resource.Transform;
    if (mask ? mask->IsContentRelativeToBox
             : std::get<SVGClipPath>(resource.Resource->Value).IsContentRelativeToBox)
    {
      transform.Translate(ToSizeF(box.Location()));
      transform.Scale(box.Size());
    }
    return transform;
  }

  Maybe<SVGClipShape> SVGClipPathShape(const SVGFragment &clipPath, const RectF &box) noexcept
  {
    auto isClipped = [](const SVGFragment &fragment)
    {
      return fragment.ClipShape || (fragment.References && fragment.References->Effects.ClipPath);
    };
    auto shapes = SVGClippingShapesOf(clipPath);
    const auto &ownClip = clipPath.GeneratingBox->Style().ClipPath();
    if (shapes.size() > 1 || ownClip.IsBasicShape() || ownClip.IsBox() || isClipped(clipPath)
        || std::ranges::any_of(shapes, [&](const SVGClippingShape &shape)
                               { return isClipped(*shape.Shape) || (shape.Use && isClipped(*shape.Use)); }))
    {
      return null;
    }
    auto clip = SVGClipShape {};
    if (!shapes.empty())
    {
      const auto &[shape, use] = shapes.front();
      auto transform = SVGContentTransformIn(clipPath, box);
      if (use)
      {
        transform *= use->Transform;
      }
      clip.Path = SVGShapePath(*shape);
      clip.Path.Transform(transform * shape->Transform);
      clip.WindRule = css::ConvertToPlatform(shape->GeneratingBox->Style().ClipRule());
    }
    return clip;
  }

  RectF SVGMaskRegion(const SVGFragment &mask, const RectF &box) noexcept
  {
    const auto &resource = std::get<SVGMask>(mask.Resource->Value);
    auto region = resource.Region;
    if (resource.IsRegionRelativeToBox)
    {
      region.Scale(box.Width(), box.Height());
      region.MoveBy(box.Location());
    }
    return region;
  }

  RectF SVGRelativeRect::In(const RectF &box, SizeF viewport) const noexcept
  {
    auto basis = IsRelativeToBox ? box.Size() : viewport;
    auto rect =
      RectF(Lengths.X() + Fractions.X() * basis.Width(), Lengths.Y() + Fractions.Y() * basis.Height(),
            Lengths.Width() + Fractions.Width() * basis.Width(),
            Lengths.Height() + Fractions.Height() * basis.Height());
    if (IsRelativeToBox)
    {
      rect.MoveBy(box.Location());
    }
    return rect;
  }

  FilterEffect FilterEffectOn(const FilteredBox &box) noexcept
  {
    auto effect = FilterEffect::None;
    auto hides = false;
    auto reference = size_t {0};
    for (const auto &value : box.Style->Filter())
    {
      if (!value.Reference())
      {
        effect = value.IsIdentity() ? effect : FilterEffect::Filters;
        continue;
      }
      const auto *filter = box.Effects ? box.Effects->Filters[reference++] : nullptr;
      if (!filter)
      {
        // It's as if there were no filter at all.
        return FilterEffect::None;
      }
      if (HasSVGEffectIn(*filter, box.BoundingBox))
      {
        const auto &resource = std::get<SVGFilter>(filter->Resource->Value);
        effect = FilterEffect::Filters;
        hides |= !resource.Graph || resource.Region.In(box.BoundingBox, box.Viewport).IsEmpty();
      }
    }
    return hides ? FilterEffect::Hides : effect;
  }

  RectF FilteredBounds(const FilteredBox &box, RectF bounds, RectF *region) noexcept
  {
    auto unite = [&]
    {
      if (region)
      {
        region->Unite(bounds);
      }
    };
    unite();
    auto reference = size_t {0};
    for (const auto &value : box.Style->Filter())
    {
      if (value.Reference())
      {
        const auto &filter = *box.Effects->Filters[reference++];
        if (HasSVGEffectIn(filter, box.BoundingBox))
        {
          bounds = std::get<SVGFilter>(filter.Resource->Value).Region.In(box.BoundingBox, box.Viewport);
        }
      }
      else if (!bounds.IsEmpty())
      {
        auto outsets = value.Outsets(box.Zoom);
        bounds.Inflate(static_cast<float>(outsets.Left()), static_cast<float>(outsets.Top()),
                       static_cast<float>(outsets.Right()), static_cast<float>(outsets.Bottom()));
      }
      unite();
    }
    return bounds;
  }

  FilteredBox FilteredBoxOf(const SVGFragment &fragment) noexcept
  {
    const auto &style = fragment.GeneratingBox->Style();
    return {.Style = &style,
            .Effects = fragment.References ? &fragment.References->Effects : nullptr,
            .BoundingBox = fragment.ObjectBoundingBox.value_or(RectF {}),
            .Viewport = fragment.NearestViewport,
            .Zoom = style.UsedZoomForLength().Value};
  }

  RectF SVGStrokeBoundingBox(const SVGFragment &fragment) noexcept
  {
    if (fragment.Type == SVGFragmentType::Image)
    {
      return fragment.ObjectBoundingBox.value_or(RectF {});
    }
    if (fragment.Type != SVGFragmentType::Shape)
    {
      return UniteSVGChildren(fragment, [](const SVGFragment &child)
                              { return child.Transform.MapRect(SVGStrokeBoundingBox(child)); });
    }
    return fragment.ObjectBoundingBox ? SVGShapeStrokeBounds(fragment) : RectF {};
  }

  bool IsSVGShapePainted(const SVGFragment &fragment) noexcept
  {
    return fragment.Shape.Type != SVGShapeType::None
           && css::used::Visibility(fragment.GeneratingBox->Style()) == css::computed::Visibility::Visible;
  }

  bool IsSVGImagePainted(const SVGFragment &fragment) noexcept
  {
    return fragment.Image
           && css::used::Visibility(fragment.GeneratingBox->Style()) == css::computed::Visibility::Visible;
  }

  RectF SVGContentInkBounds(const SVGFragment &fragment, SVGInnerOutlines outlines) noexcept
  {
    if (fragment.Type == SVGFragmentType::Image)
    {
      if (!IsSVGImagePainted(fragment))
      {
        return {};
      }
      auto rect = fragment.Image->Rect;
      if (css::computed::IsNonVisibleOverflow(fragment.GeneratingBox->Style().OverflowX()))
      {
        rect.Intersect(fragment.Viewport);
      }
      return rect;
    }
    if (fragment.Type != SVGFragmentType::Shape)
    {
      return UniteSVGChildren(fragment, [&](const SVGFragment &child)
                              { return SVGInkBoundsInParent(child, outlines); });
    }
    if (!IsSVGShapePainted(fragment))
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

  RectF SVGInkBounds(const SVGFragment &fragment, SVGInnerOutlines outlines) noexcept
  {
    if ((fragment.Type == SVGFragmentType::Shape && !IsSVGShapePainted(fragment))
        || (fragment.Type == SVGFragmentType::Image && !IsSVGImagePainted(fragment)))
    {
      return {};
    }
    auto bounds = SVGContentInkBounds(fragment, outlines);
    auto box = FilteredBoxOf(fragment);
    switch (FilterEffectOn(box))
    {
      case FilterEffect::None:    break;
      case FilterEffect::Filters: bounds = FilteredBounds(box, bounds); break;
      case FilterEffect::Hides:   return {};
    }
    return ClipSVGInkBounds(fragment, bounds);
  }

  RectF SVGInkBoundsInParent(const SVGFragment &fragment, SVGInnerOutlines outlines) noexcept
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
      // It's past its clip, and in a shape's or image's own user space or a group's parent's.
      auto outlined = SVGInkBounds(fragment, SVGInnerOutlines::Exclude);
      if (fragment.Type == SVGFragmentType::Shape || fragment.Type == SVGFragmentType::Image)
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
}
