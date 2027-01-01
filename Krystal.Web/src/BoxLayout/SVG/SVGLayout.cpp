#include "Krystal.Web/BoxLayout/SVG/SVGLayout.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGResource.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/SVG/SVGTextLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutDescendantIterator.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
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
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Painting/Effects/TransformOperationData.hpp"
#include "Krystal.Web/SVG/Elements/SVGAElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGCircleElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGClipPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGDefsElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEImageElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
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
#include "Krystal.Web/SVG/Elements/SVGTextElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"
#include "Krystal.Web/SVG/GradientAttributes.hpp"
#include "Krystal.Web/SVG/Graphics/Filters/SVGFilterPrimitives.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/MarkerTypes.hpp"
#include "Krystal.Web/SVG/PatternAttributes.hpp"
#include "Krystal.Web/SVG/SVGPathData.hpp"
#include "Krystal.Web/SVG/SVGSubpathData.hpp"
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
      return UniteSVGStrokeBounds(fragment, path.StrokeBoundingRect(
                                              [&](GraphicsContext &context)
                                              {
                                                ApplySVGStroke(context, stroke,
                                                               fragment.GeneratingBox->Style());
                                                context.SetLineDash({}, 0);
                                              }));
    }

    /// @brief @p bounds, the object bounding box of @p part of a `<text>`, with those of its strokes.
    KRYS_NODISCARD RectF SVGTextStrokeBounds(const SVGTextPart &part, RectF bounds) noexcept
    {
      const auto &text = *part.Text;
      for (const auto &run : Span(text.Runs).subspan(part.FirstRun, part.EndRun - part.FirstRun))
      {
        const auto &box = text.Boxes[run.Box];
        const auto &transform = box.Stroke.NonScalingTransform;
        if (box.Style->Stroke().IsNone() || (transform && !transform->IsInvertible()))
        {
          continue;
        }
        auto outline = Path {};
        for (const auto &piece : text.PiecesOf(run))
        {
          outline.AddPath(text.OutlineOf(piece), transform.value_or(AffineTransform {}));
        }
        auto stroked = outline.StrokeBoundingRect(
          [&](GraphicsContext &context)
          {
            ApplySVGStroke(context, box.Stroke, *box.Style);
            context.SetLineDash({}, 0);
          });
        stroked = transform ? transform->Inverse()->MapRect(stroked) : stroked;
        if (!stroked.IsNaN())
        {
          bounds.Unite(stroked);
        }
      }
      return bounds;
    }

    /// @brief Lays out the content of a document's outermost `<svg>`s.
    class SVGLayout
    {
    private:
      const BoxTree &_tree;
      LayoutSize _viewportSize;
      List<Ref<SVGRootFragment>> _roots;
      /// @brief The outermost `<svg>`s to lay out, the others being as they were, or null if it's all.
      Maybe<Span<Element *const>> _changed;

    public:
      /// @param viewportSize The size of the document's initial containing block.
      /// @param changed The outermost `<svg>`s to lay out, if the others already are.
      SVGLayout(const BoxTree &tree, LayoutSize viewportSize,
                Maybe<Span<Element *const>> changed = null) noexcept
          : _tree(tree), _viewportSize(viewportSize), _changed(changed)
      {
      }

      /// @brief What's been laid out.
      KRYS_NODISCARD const List<Ref<SVGRootFragment>> &Roots() const noexcept
      {
        return _roots;
      }

      /// @brief Lays out the content of the outermost `<svg>`s in @p fragment, and in the
      /// `<foreignObject>`s in those.
      void LayOutRoots(BoxFragment &fragment) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        if (box.IsReplacedBox())
        {
          if (const auto *element = _tree.GeneratingElement(box); element && Is<SVGElement>(*element))
          {
            if (_changed && fragment.SVG && !std::ranges::contains(*_changed, element))
            {
              // What it refers to may be new.
              auto cached = ShareRef(const_cast<SVGRootFragment &>(*fragment.SVG));
              LayOutRootsIn(cached->Content);
              _roots.push_back(krys::move(cached));
              return;
            }
            const auto &svgBox = Downcast<ElementBox>(box);
            if (const auto cached =
                  _changed ? nullptr : svgBox.LaidOutSVGIn(fragment.ContentBoxRect, _viewportSize))
            {
              LayOutRootsIn(cached->Content);
              _roots.push_back(ShareRef(*cached));
              fragment.SVG = cached;
              return;
            }
            if (const auto resized = _changed ? nullptr : ResizeRoot(svgBox, fragment.ContentBoxRect))
            {
              svgBox.CacheLaidOutSVG(*resized, fragment.ContentBoxRect, _viewportSize);
              _roots.push_back(ShareRef(*resized));
              fragment.SVG = resized;
              return;
            }
            _tree.ForgetSVGReferences();
            auto root = CreateRef<SVGRootFragment>(LayOutRoot(svgBox, fragment.ContentBoxRect));
            root->ViewBoxSize = Downcast<SVGSvgElement>(ElementOf(svgBox)).CurrentViewBoxRect().Size();
            root->GoesBySize = GoesBySize(root->Content);
            svgBox.CacheLaidOutSVG(*root, fragment.ContentBoxRect, _viewportSize);
            _roots.push_back(root);
            fragment.SVG = root;
          }
          return;
        }
        for (auto &child : fragment.Children)
        {
          LayOutRoots(child);
        }
      }

    private:
      /// @brief Does the same with those in the `<foreignObject>`s in @p svg.
      void LayOutRootsIn(SVGFragment &svg) noexcept
      {
        if (svg.ForeignContent)
        {
          LayOutRoots(*svg.ForeignContent);
        }
        for (auto &child : svg.Children)
        {
          LayOutRootsIn(child);
        }
      }

      /// @brief Whether anything in @p fragment goes by what takes its view box to where it's shown.
      KRYS_NODISCARD static bool GoesBySize(const SVGFragment &fragment) noexcept
      {
        const auto &text = fragment.Text;
        return fragment.ForeignContent || fragment.Shape.Stroke.NonScalingTransform
               || (text
                   && std::ranges::any_of(text->Boxes, [](const auto &box)
                                          { return box.Stroke.NonScalingTransform.has_value(); }))
               || std::ranges::any_of(fragment.Children, GoesBySize);
      }

      /// @brief The content of the outermost `<svg>` that @p box is of as it was last laid out, now shown in
      /// @p contentBox, if that only scales it and moves it and nothing else has it.
      KRYS_NODISCARD RefPtr<SVGRootFragment> ResizeRoot(const ElementBox &box,
                                                        const LayoutRect &contentBox) noexcept
      {
        constexpr uint32 OwnRefs = 2;
        auto last = box.LastLaidOutSVG();
        auto &svg = Downcast<SVGSvgElement>(ElementOf(box));
        const auto viewBoxSize = svg.CurrentViewBoxRect().Size();
        if (!last || last->GoesBySize || viewBoxSize.IsEmpty() || viewBoxSize != last->ViewBoxSize
            || last->GetRefCount() != OwnRefs)
        {
          return nullptr;
        }
        (void)PlaceRoot(last->Content, svg, box.Style().UsedZoom(), contentBox);
        return last;
      }

      /// @brief Gives @p fragment, of the outermost @p svg, its place in @p contentBox.
      /// @return What takes its user space to its viewport's.
      AffineTransform PlaceRoot(SVGFragment &fragment, const SVGSvgElement &svg, float zoom,
                                const LayoutRect &contentBox) noexcept
      {
        fragment.HasEmptyViewBox = svg.HasEmptyViewBox();
        fragment.Viewport = RectF(contentBox);
        fragment.Viewport.Scale(1 / zoom);
        const auto contentTransform =
          svg.ViewBoxToViewTransform(fragment.Viewport.Width(), fragment.Viewport.Height());
        const auto translation = svg.CurrentTranslateValue();
        fragment.Transform = AffineTransform(zoom, 0, 0, zoom, contentBox.X() + translation.X(),
                                             contentBox.Y() + translation.Y())
                             * contentTransform;
        return contentTransform;
      }

      KRYS_NODISCARD SVGFragment LayOutRoot(const ElementBox &box, const LayoutRect &contentBox) noexcept
      {
        auto &svg = Downcast<SVGSvgElement>(ElementOf(box));
        SVGFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr(&box);
        fragment.Type = SVGFragmentType::Root;
        const auto contentTransform = PlaceRoot(fragment, svg, box.Style().UsedZoom(), contentBox);
        LayOutChildren(fragment, ViewportSizeIn(fragment, svg));
        LayOutPlaced(fragment, contentTransform);
        return fragment;
      }

      KRYS_NODISCARD SVGElement &ElementOf(const ElementBox &box) const noexcept
      {
        return Downcast<SVGElement>(*_tree.GeneratingElement(box));
      }

      /// @brief Lays out what's in @p svg, whose viewport is @p fragment's.
      /// @return What takes its user space to its viewport's.
      AffineTransform LayOutViewportContent(SVGFragment &fragment, const SVGSvgElement &svg) noexcept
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

      void LayOutChildren(SVGFragment &fragment, SizeF viewport) noexcept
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
      KRYS_NODISCARD SVGFragment LayOut(const ElementBox &box, SizeF viewport) noexcept
      {
        auto &element = ElementOf(box);
        auto lengths = svg::LengthContext(&element, viewport);
        SVGFragment fragment;
        fragment.GeneratingBox = ShareCheckedPtr(&box);
        fragment.Type = *SVGFragmentTypeOf(element, box.Style().Display());
        if (fragment.Type == SVGFragmentType::Container && StandsForUse(element))
        {
          fragment.Type = SVGFragmentType::Use;
        }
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
              fragment.UseOffset = PointF(offset.X(), offset.Y());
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
                                 SizeOf(width, height, style.UsedZoomForLength(), lengths, viewport)};
            auto contentTransform = LayOutViewportContent(fragment, svg);
            auto inParent =
              AffineTransform::CreateTranslation(ToSizeF(fragment.Viewport.Location())) * contentTransform;
            // Its transform moves its viewport too.
            fragment.ViewportTransform = LocalTransform(fragment, element, inParent);
            fragment.Transform = fragment.ViewportTransform * inParent;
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
          case SVGFragmentType::ForeignObject:
          {
            LayOutForeignObject(fragment, lengths);
            fragment.Transform = LocalTransform(fragment, element);
            break;
          }
          case SVGFragmentType::Text:
          {
            LayOutSVGText(fragment, _tree, viewport);
            fragment.Transform = LocalTransform(fragment, element);
            break;
          }
          // What's in a `<text>` is laid out with it.
          case SVGFragmentType::TextSpan: krys_unreachable();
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
      /// @param content What takes the space those are in to the one that's transformed.
      KRYS_NODISCARD static AffineTransform LocalTransform(const SVGFragment &fragment,
                                                           const SVGElement &element,
                                                           const AffineTransform &content = {}) noexcept
      {
        const auto &style = fragment.GeneratingBox->Style();
        auto box = css::computed::ToGeometryBox(style.TransformBox());
        auto reference = SVGReferenceBoxOf(fragment, box);
        if (box != css::computed::GeometryBox::ViewBox)
        {
          reference = content.MapRect(reference);
        }
        auto data = TransformOperationData(reference, null, true);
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
        if (css::computed::HasMarkers(style))
        {
          shape.MarkerPositions = svg::MarkerPositionsOf(element, style, lengths);
        }
      }

      static void LayOutStroke(SVGShape &shape, const Path &path, const SVGElement &element,
                               const css::ComputedStyle &style, const svg::LengthContext &lengths) noexcept
      {
        auto &stroke = shape.Stroke;
        stroke = SVGStrokeOf(style, lengths);
        if (style.Stroke().IsNone())
        {
          return;
        }
        // Dashes are distances along the path, in `pathLength`'s units if the shape has one.
        if (const auto &geometry = Downcast<SVGGeometryElement>(element);
            !stroke.Dashes.empty() && geometry.PathLength())
        {
          auto length = path.Length();
          for (auto &dash : stroke.Dashes)
          {
            dash = geometry.ScaleDistanceAlongPath(dash, length);
          }
          stroke.DashOffset = geometry.ScaleDistanceAlongPath(stroke.DashOffset, length);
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

      /// @brief How large @p width and @p height make an `<svg>` in another: what isn't given is
      /// @p automatic's.
      /// @see https://svgwg.org/svg2-draft/geometry.html#Sizing
      KRYS_NODISCARD static SizeF SizeOf(const css::computed::PreferredSize &width,
                                         const css::computed::PreferredSize &height, css::ZoomFactor zoom,
                                         const svg::LengthContext &lengths, SizeF automatic) noexcept
      {
        // The sizing keywords are all as `auto` is.
        auto given = [&](const css::computed::PreferredSize &size, svg::LengthDirection direction)
        {
          return size.IsSpecified() ? Maybe<float>(lengths.ValueForLength(size, zoom, direction)) : null;
        };
        return {given(width, svg::LengthDirection::Horizontal).value_or(automatic.Width()),
                given(height, svg::LengthDirection::Vertical).value_or(automatic.Height())};
      }

      /// @brief How large @p style makes an `<image>` or a `<foreignObject>`, within the limits it sets. A
      /// side that isn't given keeps the ratio of @p natural to one that's limited, if there's one.
      /// @see https://svgwg.org/svg2-draft/geometry.html#Sizing
      KRYS_NODISCARD static SizeF LimitedSizeOf(const css::ComputedStyle &style,
                                                const svg::LengthContext &lengths,
                                                const ImageNaturalDimensions &natural,
                                                SizeF automatic) noexcept
      {
        auto zoom = style.UsedZoomForLength();
        auto limited = [&](float length, svg::LengthDirection direction)
        {
          return lengths.WithinLimits(length, style, direction);
        };
        auto given = [&](const css::computed::PreferredSize &size, svg::LengthDirection direction)
        {
          return size.IsSpecified()
                   ? Maybe<float>(limited(lengths.ValueForLength(size, zoom, direction), direction))
                   : null;
        };
        auto width = given(style.Width(), svg::LengthDirection::Horizontal);
        auto height = given(style.Height(), svg::LengthDirection::Vertical);
        auto size = natural.SizeFor(width, height, automatic);
        if (auto within = limited(size.Width(), svg::LengthDirection::Horizontal); within != size.Width())
        {
          width = within;
          size = natural.SizeFor(width, height, automatic);
        }
        if (auto within = limited(size.Height(), svg::LengthDirection::Vertical); within != size.Height())
        {
          size = natural.SizeFor(width, within, automatic);
        }
        return {limited(size.Width(), svg::LengthDirection::Horizontal), size.Height()};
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
                             LimitedSizeOf(style, lengths, hasLoaded ? natural : ImageNaturalDimensions {},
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

      /// @brief Lays out the `<foreignObject>` @p fragment, and with CSS, what's in it.
      /// @see https://svgwg.org/svg2-draft/embedded.html#ForeignObjectElement
      void LayOutForeignObject(SVGFragment &fragment, const svg::LengthContext &lengths) noexcept
      {
        const auto &style = fragment.GeneratingBox->Style();
        fragment.Viewport = {PositionOf(style, lengths), LimitedSizeOf(style, lengths, {}, SizeF {})};
        if (fragment.Viewport.IsEmpty())
        {
          return;
        }
        fragment.ObjectBoundingBox = fragment.Viewport;
        const auto &root = Downcast<InitialContainingBlock>(*fragment.GeneratingBox->FirstChild());
        fragment.ForeignContent = CreateUnique<BoxFragment>(
          LayoutForeignContent(_tree, root, LayoutSize(fragment.Viewport.Size()), _viewportSize));
        LayOutRoots(*fragment.ForeignContent);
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
        auto place = [&](SVGStroke &stroke, const css::ComputedStyle &strokeStyle)
        {
          if (strokeStyle.VectorEffect() == css::computed::VectorEffect::NonScalingStroke)
          {
            // @see https://svgwg.org/svg2-draft/coords.html#VectorEffects
            stroke.NonScalingTransform = transform;
          }
        };
        if (fragment.Type == SVGFragmentType::Shape)
        {
          place(fragment.Shape.Stroke, style);
        }
        if (fragment.Text)
        {
          for (auto &box : fragment.Text->Boxes)
          {
            place(box.Stroke, *box.Style);
          }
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
          CreateUnique<SVGClipShape>(*SVGClipShapeIn(style, SVGReferenceBoxOf(fragment, box)));
      }
    };

    /// @brief Finds what the SVG elements of a document, and the effects of its other boxes, refer to, once
    /// they're all laid out.
    /// @see https://svgwg.org/svg2-draft/linking.html#processingURL
    class SVGReferenceFinder
    {
    private:
      const BoxTree &_tree;

      /// @brief The content of the outermost `<svg>`s.
      const List<Ref<SVGRootFragment>> &_roots;

      /// @brief The fragments elements can refer to, by the elements that generated them.
      HashMap<const Element *, const SVGFragment *> _resources;

      RefPtr<SVGBoxEffects> _boxEffects;

      /// @brief The outermost `<svg>` whose content is being looked at.
      const Element *_svg {nullptr};

    public:
      SVGReferenceFinder(const BoxTree &tree, const List<Ref<SVGRootFragment>> &roots) noexcept
          : _tree(tree), _roots(roots)
      {
      }

      /// @brief Gives the SVG elements' fragments what they refer to.
      /// @return What the effects of the boxes outside the outermost `<svg>`s, in the `<foreignObject>`s in
      /// them, and of the `<svg>`s refer to, or null if that's nothing.
      KRYS_NODISCARD RefPtr<const SVGBoxEffects> Find() noexcept
      {
        for (const auto &root : _roots)
        {
          AddResources(root->Content);
        }
        FindBoxEffects(_tree.Root());
        for (const auto &root : _roots)
        {
          _svg = _tree.GeneratingElement(*root->Content.GeneratingBox);
          FindReferences(root->Content);
        }
        FindFilteredElements();
        RemoveCircularReferences();
        return _boxEffects;
      }

    private:
      /// @brief Finds what the effects of the boxes in @p root, an initial containing block, refer to.
      void FindBoxEffects(const ElementBox &root) noexcept
      {
        if (_resources.empty())
        {
          return;
        }
        for (const auto &box : DescendantsOfType<Box>(root))
        {
          if (!MayReferToEffects(box.Style()))
          {
            continue;
          }
          const auto *element = _tree.GeneratingElement(box);
          auto effects =
            FindEffects(box.Style(), element ? element->TreeScopeForSVGReferences() : _tree.GetDocument());
          if (effects != SVGEffects {})
          {
            if (!_boxEffects)
            {
              _boxEffects = CreateRef<SVGBoxEffects>();
            }
            _boxEffects->ByBox.insert_or_assign(&box, krys::move(effects));
          }
        }
      }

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

      /// @brief Whether @p style has any that could, which few do.
      KRYS_NODISCARD static bool MayReferToEffects(const css::ComputedStyle &style) noexcept
      {
        return style.ClipPath().TryReference() || !style.Filter().IsNone()
               || std::ranges::any_of(style.MaskLayers().UsedValues(), [](const auto &layer)
                                      { return layer.GetImage().TryStyleImage() != nullptr; });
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
        if (css::HasImageInAnyLayer(style.MaskLayers()))
        {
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
        // A `<use>`'s are for what's drawn for it, which may be painted with them.
        if (fragment.Type == SVGFragmentType::Shape || fragment.Type == SVGFragmentType::Use)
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
        fragment.References =
          references != SVGReferences {} ? CreateUnique<SVGReferences>(krys::move(references)) : nullptr;
        if (fragment.Text)
        {
          for (auto &box : fragment.Text->Boxes)
          {
            const auto &boxScope = TreeScopeOf(*box.Box);
            box.FillServer = Find<SVGGradient, SVGPattern>(box.Style->Fill().TryAnyUrl(), boxScope);
            box.StrokeServer = Find<SVGGradient, SVGPattern>(box.Style->Stroke().TryAnyUrl(), boxScope);
          }
        }
        if (auto *pattern = fragment.Resource ? std::get_if<SVGPattern>(&fragment.Resource->Value) : nullptr)
        {
          FindPatternContent(*pattern, Downcast<SVGPatternElement>(Downcast<SVGElement>(element)));
        }
        if (fragment.ForeignContent)
        {
          FindBoxEffects(ForeignRootOf(fragment));
        }
        for (auto &child : fragment.Children)
        {
          FindReferences(child);
        }
      }

      /// @brief Where the elements that the style of @p box, which has text in it, refers to are.
      KRYS_NODISCARD const DocumentOrShadowRoot &TreeScopeOf(const ElementBox &box) const noexcept
      {
        const auto *element = _tree.GeneratingElement(box);
        for (const auto *ancestor = &box; !element && ancestor->HasParent();)
        {
          ancestor = &ancestor->Parent();
          element = _tree.GeneratingElement(*ancestor);
        }
        return (element ? element : _svg)->TreeScopeForSVGReferences();
      }

      void FindPatternContent(SVGPattern &pattern, const SVGPatternElement &element) const noexcept
      {
        pattern.Content = nullptr;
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

      /// @brief The initial containing block of what's in the `<foreignObject>` @p fragment.
      KRYS_NODISCARD static const ElementBox &ForeignRootOf(const SVGFragment &fragment) noexcept
      {
        return Downcast<ElementBox>(*fragment.ForeignContent->GeneratingBox);
      }

      /// @brief Finds the elements that the `<feImage>`s draw. Those are any that are painted, not only ones
      /// that others refer to.
      void FindFilteredElements() const noexcept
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
            image->Element = nullptr;
            if (auto drawn = imageElement->ReferencedElement())
            {
              for (const auto &root : _roots)
              {
                image->Element = image->Element ? image->Element : FindPainted(root->Content, *drawn);
              }
            }
            ++image;
          }
        }
      }

      /// @brief The fragment that @p element generated in @p fragment, if it's painted as part of what it's
      /// in, or null: also if it's in a `<text>`, as only all of that can be drawn anywhere else.
      KRYS_NODISCARD const SVGFragment *FindPainted(const SVGFragment &fragment,
                                                    const SVGElement &element) const noexcept
      {
        for (const auto &child : fragment.Children)
        {
          if (_tree.GeneratingElement(*child.GeneratingBox) == &element)
          {
            return child.Type != SVGFragmentType::Hidden && child.Type != SVGFragmentType::TextSpan ? &child
                                                                                                    : nullptr;
          }
          if (const auto *found = FindPainted(child, element))
          {
            return found;
          }
        }
        return nullptr;
      }

      static void ForEachReference(SVGEffects &effects, auto &&visit) noexcept
      {
        if (effects.ClipPath)
        {
          visit(effects.ClipPath);
        }
        for (auto *references : {&effects.Masks, &effects.Filters})
        {
          for (auto &reference : *references)
          {
            if (reference)
            {
              visit(reference);
            }
          }
        }
      }

      /// @brief Calls @p visit with each reference that drawing what's in @p fragment follows.
      void ForEachReference(const SVGFragment &fragment, auto &&visit) const noexcept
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
          ForEachReference(references->Effects, visit);
          for (auto *reference : {&references->Fill, &references->Stroke, &references->MarkerStart,
                                  &references->MarkerMid, &references->MarkerEnd})
          {
            if (*reference)
            {
              visit(*reference);
            }
          }
        }
        if (auto *text = fragment.Text.get())
        {
          for (auto &box : text->Boxes)
          {
            for (auto *server : {&box.FillServer, &box.StrokeServer})
            {
              if (*server)
              {
                visit(*server);
              }
            }
          }
        }
        if (fragment.ForeignContent)
        {
          for (const auto &box : DescendantsOfType<Box>(ForeignRootOf(fragment)))
          {
            if (_boxEffects)
            {
              if (auto effects = _boxEffects->ByBox.find(&box); effects != _boxEffects->ByBox.end())
              {
                ForEachReference(effects->second, visit);
              }
            }
            auto root = std::ranges::find_if(_roots, [&](const Ref<SVGRootFragment> &candidate)
                                             { return candidate->Content.GeneratingBox.get() == &box; });
            if (root != _roots.end())
            {
              ForEachReference((*root)->Content, visit);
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
      KRYS_NODISCARD bool Draws(const SVGFragment &fragment, const SVGFragment &target,
                                HashSet<const SVGFragment *> &visited) const noexcept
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

      /// @brief Removes the references that lead back to themselves, which are invalid. Where they go by way
      /// of an `<feImage>`, only what that draws goes, as in Chrome: the filter it's in still applies.
      /// @see https://svgwg.org/svg2-draft/linking.html#TermInvalidReference
      void RemoveCircularReferences() const noexcept
      {
        for (auto inFilters : {true, false})
        {
          List<const SVGFragment **> circular;
          for (const auto &[element, resource] : _resources)
          {
            if (HoldsAlternative<SVGFilter>(resource->Resource->Value) != inFilters)
            {
              continue;
            }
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
      }
    };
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
    if (Is<SVGForeignObjectElement>(element))
    {
      return SVGFragmentType::ForeignObject;
    }
    if (Is<SVGTextElement>(element))
    {
      return SVGFragmentType::Text;
    }
    return null;
  }

  SVGFragment::SVGFragment() noexcept = default;

  SVGFragment::SVGFragment(SVGFragment &&) noexcept = default;

  SVGFragment &SVGFragment::operator=(SVGFragment &&) noexcept = default;

  SVGFragment::~SVGFragment() noexcept = default;

  SVGRootFragment::SVGRootFragment(SVGFragment content) noexcept : Content(krys::move(content))
  {
  }

  SVGRootFragment::~SVGRootFragment() noexcept = default;

  void LayOutSVGContents(BoxFragment &fragment, const BoxTree &tree) noexcept
  {
    auto layout = SVGLayout(tree, fragment.BorderBoxRect.Size());
    layout.LayOutRoots(fragment);
    if (auto cached = tree.CachedSVGReferences())
    {
      if (*cached)
      {
        fragment.EnsureRareData().BoxEffects = krys::move(*cached);
      }
      return;
    }
    fragment.EnsureRareData().BoxEffects = SVGReferenceFinder(tree, layout.Roots()).Find();
  }

  void LayOutChangedSVGs(BoxFragment &fragment, const BoxTree &tree, Span<Element *const> svgs) noexcept
  {
    auto layout = SVGLayout(tree, fragment.BorderBoxRect.Size(), svgs);
    layout.LayOutRoots(fragment);
    fragment.EnsureRareData().BoxEffects = SVGReferenceFinder(tree, layout.Roots()).Find();
  }

  namespace
  {
    /// @brief Gathers @p fragment, which holds none of what's in other `<svg>`s, and all that's in it.
    void ListSVGFragments(const SVGFragment &fragment, HashSet<const SVGFragment *> &fragments) noexcept
    {
      fragments.insert(&fragment);
      for (const auto &child : fragment.Children)
      {
        ListSVGFragments(child, fragments);
      }
    }

    KRYS_NODISCARD bool RefersInto(const SVGEffects &effects,
                                   const HashSet<const SVGFragment *> &targets) noexcept
    {
      const auto isTarget = [&](const SVGFragment *reference)
      {
        return reference && targets.contains(reference);
      };
      return isTarget(effects.ClipPath) || std::ranges::any_of(effects.Masks, isTarget)
             || std::ranges::any_of(effects.Filters, isTarget);
    }

    KRYS_NODISCARD bool RefersInto(const SVGFragment &fragment,
                                   const HashSet<const SVGFragment *> &targets) noexcept
    {
      const auto isTarget = [&](const SVGFragment *reference)
      {
        return reference && targets.contains(reference);
      };
      if (const auto *references = fragment.References.get())
      {
        if (RefersInto(references->Effects, targets) || isTarget(references->Fill)
            || isTarget(references->Stroke) || isTarget(references->MarkerStart)
            || isTarget(references->MarkerMid) || isTarget(references->MarkerEnd))
        {
          return true;
        }
      }
      if (fragment.Text
          && std::ranges::any_of(fragment.Text->Boxes, [&](const auto &box)
                                 { return isTarget(box.FillServer) || isTarget(box.StrokeServer); }))
      {
        return true;
      }
      if (fragment.Resource)
      {
        const auto *pattern = std::get_if<SVGPattern>(&fragment.Resource->Value);
        const auto *filter = std::get_if<SVGFilter>(&fragment.Resource->Value);
        if ((pattern && isTarget(pattern->Content))
            || (filter && std::ranges::any_of(filter->Images, isTarget, &SVGFilterImage::Element)))
        {
          return true;
        }
      }
      return std::ranges::any_of(fragment.Children,
                                 [&](const SVGFragment &child) { return RefersInto(child, targets); });
    }

    /// @brief Gathers the outermost `<svg>`s' content in @p fragment, those in `<foreignObject>`s too.
    void ListSVGRoots(const BoxFragment &fragment, SmallList<const SVGFragment *, 16> &roots) noexcept
    {
      if (fragment.SVG)
      {
        roots.push_back(&fragment.SVG->Content);
        const auto listForeign = [&](this auto &&self, const SVGFragment &svg) -> void
        {
          if (svg.ForeignContent)
          {
            ListSVGRoots(*svg.ForeignContent, roots);
          }
          for (const auto &child : svg.Children)
          {
            self(child);
          }
        };
        listForeign(fragment.SVG->Content);
      }
      for (const auto &child : fragment.Children)
      {
        ListSVGRoots(child, roots);
      }
    }
  }

  bool IsUsedOutsideSVGs(const BoxFragment &root, const BoxTree &tree, Span<Element *const> svgs) noexcept
  {
    SmallList<const SVGFragment *, 16> roots;
    ListSVGRoots(root, roots);
    const auto isOneOf = [&](const SVGFragment *content)
    {
      return std::ranges::contains(svgs, tree.GeneratingElement(*content->GeneratingBox));
    };
    HashSet<const SVGFragment *> fragments;
    for (const auto *content : roots)
    {
      if (isOneOf(content))
      {
        ListSVGFragments(*content, fragments);
      }
    }
    return (root.RareData().BoxEffects
            && std::ranges::any_of(root.RareData().BoxEffects->ByBox, [&](const auto &effects)
                                   { return RefersInto(effects.second, fragments); }))
           || std::ranges::any_of(roots, [&](const SVGFragment *content)
                                  { return !isOneOf(content) && RefersInto(*content, fragments); });
  }

  List<const Box *> SVGUsersOf(const BoxFragment &root, const BoxTree &tree,
                               Span<Element *const> svgs) noexcept
  {
    List<const Box *> users;
    SmallList<const SVGFragment *, 16> others;
    ListSVGRoots(root, others);
    HashSet<const SVGFragment *> fragments;
    erase_if(others,
             [&](const SVGFragment *content)
             {
               const auto isChanged =
                 std::ranges::contains(svgs, tree.GeneratingElement(*content->GeneratingBox));
               if (isChanged)
               {
                 ListSVGFragments(*content, fragments);
               }
               return isChanged;
             });
    for (auto isAny = true; isAny;)
    {
      isAny = erase_if(others,
                       [&](const SVGFragment *content)
                       {
                         if (!RefersInto(*content, fragments))
                         {
                           return false;
                         }
                         users.push_back(content->GeneratingBox.get());
                         ListSVGFragments(*content, fragments);
                         return true;
                       })
              > 0;
    }
    if (root.RareData().BoxEffects)
    {
      for (const auto &[box, effects] : root.RareData().BoxEffects->ByBox)
      {
        if (RefersInto(effects, fragments))
        {
          users.push_back(box);
        }
      }
    }
    return users;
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

  SVGStroke SVGStrokeOf(const css::ComputedStyle &style, const svg::LengthContext &lengths) noexcept
  {
    // All of an SVG is scaled where it's zoomed.
    auto zoom = css::ZoomFactor(1, style.DeviceScaleFactor());
    auto stroke = SVGStroke {};
    auto width = lengths.ValueForLength(style.StrokeWidth(), zoom);
    stroke.Width = std::isnan(width) ? 0.f : width;
    if (style.Stroke().IsNone() || style.StrokeDashArray().IsNone())
    {
      return stroke;
    }
    for (const auto &dash : style.StrokeDashArray())
    {
      stroke.Dashes.push_back(lengths.ValueForLength(dash, zoom));
    }
    if (std::ranges::none_of(stroke.Dashes, [](float dash) { return dash > 0; }))
    {
      stroke.Dashes.clear();
    }
    stroke.DashOffset = lengths.ValueForLength(style.StrokeDashOffset(), zoom);
    return stroke;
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
      const auto *marker = position.Place == svg::MarkerPlace::Start ? references.MarkerStart
                           : position.Place == svg::MarkerPlace::Mid ? references.MarkerMid
                                                                     : references.MarkerEnd;
      if (!marker || marker->Viewport.IsEmpty() || marker->HasEmptyViewBox)
      {
        continue;
      }
      const auto &placing = std::get<SVGMarker>(marker->Resource->Value);
      auto &placed = markers.emplace_back(marker);
      placed.Transform.Translate(ToSizeF(position.Vertex));
      placed.Transform.Rotate(placing.Angle.value_or(
        position.Place == svg::MarkerPlace::Start && placing.ReversesAtStart ? position.Angle - 180
                                                                             : position.Angle));
      if (placing.ScalesWithStroke)
      {
        // A stroke that doesn't scale is as wide as this once its shape has been scaled.
        const auto &[width, dashes, dashOffset, strokeSpace] = fragment.Shape.Stroke;
        auto scale =
          strokeSpace ? std::hypot(strokeSpace->XScale(), strokeSpace->YScale()) / std::numbers::sqrt2 : 1.;
        placed.Transform.Scale(scale ? width / scale : 0.);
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
      if (shape
          && (shape->Type == SVGFragmentType::Text
                ? shape->ObjectBoundingBox.has_value()
                : shape->Type == SVGFragmentType::Shape && IsSVGShapePainted(*shape)))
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
    if (shapes.size() > 1 || (!shapes.empty() && shapes.front().Shape->Type == SVGFragmentType::Text)
        || ownClip.IsBasicShape() || ownClip.IsBox() || isClipped(clipPath)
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
            .BoundingBox = SVGEffectBoxOf(fragment),
            .Viewport = fragment.NearestViewport,
            .Zoom = style.UsedZoomForLength().Value};
  }

  RectF UniteSVGChildren(const SVGFragment &fragment,
                         const Func<RectF(const SVGFragment &)> &boundsOf) noexcept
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

  RectF UniteSVGStrokeBounds(const SVGFragment &fragment, RectF bounds) noexcept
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

  RectF SVGStrokeBoundingBox(const SVGFragment &fragment) noexcept
  {
    if (fragment.Type == SVGFragmentType::Image || fragment.Type == SVGFragmentType::ForeignObject)
    {
      return fragment.ObjectBoundingBox.value_or(RectF {});
    }
    if (fragment.TextPart.Text)
    {
      return fragment.ObjectBoundingBox ? SVGTextStrokeBounds(fragment.TextPart, *fragment.ObjectBoundingBox)
                                        : RectF {};
    }
    if (fragment.Type != SVGFragmentType::Shape)
    {
      return UniteSVGChildren(fragment, [](const SVGFragment &child)
                              { return child.Transform.MapRect(SVGStrokeBoundingBox(child)); });
    }
    return fragment.ObjectBoundingBox ? SVGShapeStrokeBounds(fragment) : RectF {};
  }

  RectF SVGEffectBoxOf(const SVGFragment &fragment) noexcept
  {
    const auto &box = fragment.Type == SVGFragmentType::TextSpan ? fragment.TextPart.Text->ObjectBoundingBox
                                                                 : fragment.ObjectBoundingBox;
    return box.value_or(RectF {});
  }

  RectF SVGEffectStrokeBoxOf(const SVGFragment &fragment) noexcept
  {
    if (fragment.Type != SVGFragmentType::TextSpan)
    {
      return SVGStrokeBoundingBox(fragment);
    }
    const auto &text = *fragment.TextPart.Text;
    return text.ObjectBoundingBox
             ? SVGTextStrokeBounds({.Text = &text, .EndRun = text.Runs.size()}, *text.ObjectBoundingBox)
             : RectF {};
  }

  RectF SVGReferenceBoxOf(const SVGFragment &fragment, css::computed::GeometryBox box) noexcept
  {
    switch (box)
    {
      case css::computed::GeometryBox::ContentBox:
      case css::computed::GeometryBox::PaddingBox:
      case css::computed::GeometryBox::FillBox:    return SVGEffectBoxOf(fragment);
      case css::computed::GeometryBox::BoxMissing:
      case css::computed::GeometryBox::BorderBox:
      case css::computed::GeometryBox::MarginBox:
      case css::computed::GeometryBox::StrokeBox:  return SVGEffectStrokeBoxOf(fragment);
      case css::computed::GeometryBox::ViewBox:    return {{}, fragment.NearestViewport};
    }
    krys_unreachable();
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
}
