#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/SVG/MarkerPositions.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  class Box;
  struct BoxFragment;
  class BoxTree;
  class ElementBox;
  struct SVGFragment;
  struct SVGPlacedImage;
  struct SVGResource;
  struct SVGText;

  enum class SVGFragmentType : uint8
  {
    /// @brief The outermost `<svg>`'s content.
    Root,

    /// @brief A group of other fragments: a `<g>`, `<a>` or `<switch>`.
    Container,

    /// @brief A `<use>`: a group of what it shows.
    Use,

    /// @brief An inner `<svg>`, which establishes a viewport.
    Viewport,

    /// @brief An element whose content is only painted where it's referred to, such as `<defs>` or a
    /// `<clipPath>`.
    Hidden,
    Shape,

    /// @brief An `<image>`.
    Image,

    /// @brief A `<foreignObject>`, which holds boxes that CSS lays out.
    ForeignObject,

    /// @brief A `<text>`.
    Text,

    /// @brief An element in a `<text>`: a `<tspan>`, `<textPath>` or `<a>`, whose text is the `<text>`'s.
    TextSpan,
  };

  enum class SVGShapeType : uint8
  {
    /// @brief Nothing, as its size or path data disables its rendering.
    None,
    Rectangle,
    Ellipse,
    Path,

    /// @brief A path that's a single line.
    Line,
  };

  /// @brief A stroke's geometry, in user units.
  struct SVGStroke
  {
    float Width {0.f};

    /// @brief Its dashes and gaps, empty if it's solid.
    List<float> Dashes;

    float DashOffset {0.f};

    /// @brief With `vector-effect: non-scaling-stroke`, what takes the shape's user space to the outermost
    /// `<svg>`'s, which it's stroked in.
    Maybe<AffineTransform> NonScalingTransform;

    KRYS_NODISCARD bool operator==(const SVGStroke &) const noexcept = default;
  };

  /// @brief What a shape element draws.
  struct SVGShape
  {
    SVGShapeType Type {SVGShapeType::None};

    /// @brief A path or line's path. A rectangle or ellipse fills the object bounding box.
    web::Path Path;

    SVGStroke Stroke;

    /// @brief Where its subpaths with no length are, if it draws dots there: with round or square caps.
    List<PointF> ZeroLengthSubpaths;

    /// @brief Its vertices and the directions there, in order, if it might have markers on them.
    List<svg::MarkerPosition> MarkerPositions;
  };

  /// @brief A path that what's painted is clipped to.
  struct SVGClipShape
  {
    web::Path Path;

    krys::WindRule WindRule {krys::WindRule::NonZero};
  };

  /// @brief The fragments a box's effects refer to, whether it's an SVG element's or not.
  struct SVGEffects
  {
    /// @brief The `<clipPath>` its `clip-path` clips it to, or null if it refers to none.
    const SVGFragment *ClipPath {nullptr};

    /// @brief The `<mask>` each of its mask layers refers to, or null for one that's an image or refers to
    /// something else; empty if they're all images.
    List<const SVGFragment *> Masks;

    /// @brief The `<filter>` each reference in its `filter` is to, or null for one to none.
    List<const SVGFragment *> Filters;

    KRYS_NODISCARD bool operator==(const SVGEffects &) const noexcept = default;
  };

  /// @brief What the effects of the boxes outside the outermost `<svg>`s, and of the `<svg>`s themselves,
  /// refer to. The copies of the root's fragment share it.
  class SVGBoxEffects final : public RefCounted<SVGBoxEffects>
  {
  public:
    /// @brief The effects of the boxes that refer to something.
    HashMap<const Box *, SVGEffects> ByBox;
  };

  /// @brief The fragments an SVG element refers to, each null if it refers to none that it can use.
  /// @see https://svgwg.org/svg2-draft/linking.html#TermInvalidReference
  struct SVGReferences
  {
    SVGEffects Effects;

    /// @brief The gradients or patterns it's painted with.
    const SVGFragment *Fill {nullptr};

    const SVGFragment *Stroke {nullptr};

    const SVGFragment *MarkerStart {nullptr};

    const SVGFragment *MarkerMid {nullptr};

    const SVGFragment *MarkerEnd {nullptr};

    KRYS_NODISCARD bool operator==(const SVGReferences &) const noexcept = default;
  };

  /// @brief The part of a `<text>`'s text that's in an element.
  struct SVGTextPart
  {
    const SVGText *Text {nullptr};

    /// @brief The first of its runs that's in the element, and the one after the last.
    size_t FirstRun {0};
    size_t EndRun {0};
  };

  /// @brief An SVG element's fragment, laid out in its own user space.
  struct SVGFragment
  {
    SVGFragment() noexcept;

    SVGFragment(SVGFragment &&) noexcept;

    SVGFragment &operator=(SVGFragment &&) noexcept;

    ~SVGFragment() noexcept;

    CheckedPtr<const ElementBox> GeneratingBox;

    SVGFragmentType Type {SVGFragmentType::Container};

    /// @brief What takes its user space to its parent's, or for the outermost `<svg>`'s, to its border box.
    AffineTransform Transform;

    /// @brief An `<svg>`'s or `<marker>`'s viewport, in its parent's user space (or for the outermost
    /// `<svg>`, relative to its border box, less the zoom); or an `<image>`'s or `<foreignObject>`'s
    /// positioning rectangle, in its own.
    RectF Viewport;

    /// @brief What takes the space an inner `<svg>`'s viewport is in to its parent's user space: the
    /// `<svg>`'s `transform`.
    AffineTransform ViewportTransform;

    /// @brief How far a `<use>` moves what it shows, inside its transform, which @p Transform includes.
    PointF UseOffset;

    /// @brief The size of the viewport it's in, in its user space, whose origin that's at: its `view-box`.
    SizeF NearestViewport;

    /// @brief Whether an `<svg>` or `<marker>` paints nothing, as its view box is empty.
    bool HasEmptyViewBox {false};

    /// @brief The tightest rectangle around the fill of what's in it, or null if there's nothing in it that's
    /// rendered.
    /// @see https://svgwg.org/svg2-draft/coords.html#TermObjectBoundingBox
    Maybe<RectF> ObjectBoundingBox;

    SVGShape Shape;

    /// @brief What an `<image>` draws, if it has anything to.
    UniquePtr<SVGPlacedImage> Image;

    /// @brief What a `<foreignObject>` holds, if it's rendered: the fragment of the initial containing block
    /// that's in, whose place is @p Viewport.
    UniquePtr<BoxFragment> ForeignContent;

    /// @brief A `<text>`'s text.
    UniquePtr<SVGText> Text;

    /// @brief What a `<text>`, or an element in one, has of that.
    SVGTextPart TextPart;

    /// @brief What its `clip-path` clips it to, if that's a basic shape or box.
    UniquePtr<SVGClipShape> ClipShape;

    /// @brief What a hidden element gives those that refer to it, if it's one they can use.
    UniquePtr<SVGResource> Resource;

    /// @brief What it refers to, or null if that's nothing. That's in the same document, not always in the
    /// same outermost `<svg>`.
    UniquePtr<SVGReferences> References;

    List<SVGFragment> Children;
  };

  /// @brief An outermost `<svg>`'s content, which the copies of its box's fragment share.
  class SVGRootFragment final : public RefCounted<SVGRootFragment>
  {
  public:
    SVGFragment Content;

    /// @brief The size of its view box, or an empty one if it has none.
    SizeF ViewBoxSize;

    /// @brief Whether anything in it may come out another way where it's shown at another size, though it has
    /// a view box: a stroke that doesn't scale, or a `<foreignObject>`.
    bool GoesBySize {false};

    explicit SVGRootFragment(SVGFragment content) noexcept;

    ~SVGRootFragment() noexcept;
  };

  /// @brief A marker on one of a shape's vertices.
  struct SVGPlacedMarker
  {
    const SVGFragment *Marker;

    /// @brief What takes the space its viewport is in to the shape's user space.
    AffineTransform Transform;
  };

  /// @brief The markers the shape @p fragment draws, in the order it draws them.
  /// @see https://svgwg.org/svg2-draft/painting.html#RenderingMarkers
  KRYS_NODISCARD List<SVGPlacedMarker> SVGMarkersOf(const SVGFragment &fragment) noexcept;

  /// @brief A shape or text that a `<clipPath>` clips to.
  struct SVGClippingShape
  {
    const SVGFragment *Shape;

    /// @brief The `<use>` that shows it, if one does.
    const SVGFragment *Use;
  };

  /// @brief The shapes and text that the `<clipPath>` @p clipPath clips to, together: those rendered among
  /// its children and what the `<use>`s among them refer to.
  /// @see https://drafts.csswg.org/css-masking-1/#ClipPathElement
  KRYS_NODISCARD List<SVGClippingShape> SVGClippingShapesOf(const SVGFragment &clipPath) noexcept;

  /// @brief What @p style's `clip-path` clips to with @p box as its reference box, if it's a basic shape or
  /// box.
  KRYS_NODISCARD Maybe<SVGClipShape> SVGClipShapeIn(const css::ComputedStyle &style,
                                                    const RectF &box) noexcept;

  /// @brief Whether @p resource, a `<clipPath>`, `<mask>` or `<filter>`, has an effect on what has @p box as
  /// its object bounding box: if it's laid out in that, only if it has a width and a height.
  /// @see https://svgwg.org/svg2-draft/coords.html#ObjectBoundingBoxUnits
  KRYS_NODISCARD bool HasSVGEffectIn(const SVGFragment &resource, const RectF &box) noexcept;

  /// @brief What takes the content of @p resource, a `<clipPath>` or `<mask>`, to the user space of what has
  /// @p box as its object bounding box.
  KRYS_NODISCARD AffineTransform SVGContentTransformIn(const SVGFragment &resource,
                                                       const RectF &box) noexcept;

  /// @brief The path the `<clipPath>` @p clipPath clips what has @p box as its object bounding box to, in its
  /// user space (an empty one if it clips it all), or null if it takes more than one.
  KRYS_NODISCARD Maybe<SVGClipShape> SVGClipPathShape(const SVGFragment &clipPath, const RectF &box) noexcept;

  /// @brief The region that the `<mask>` @p mask lets show of what has @p box as its object bounding box, in
  /// its user space.
  KRYS_NODISCARD RectF SVGMaskRegion(const SVGFragment &mask, const RectF &box) noexcept;

  /// @brief What a `filter` does to a box.
  enum class FilterEffect : uint8
  {
    /// @brief Nothing: it's none, leaves everything as it is, or refers to something that isn't a
    /// `<filter>`.
    None,
    Filters,

    /// @brief Keeps it from being painted: a `<filter>` in it has no primitives, or no region.
    Hides,
  };

  /// @brief What a box's `filter` is applied to.
  struct FilteredBox
  {
    const css::ComputedStyle *Style;

    /// @brief What its effects refer to, or null if that's nothing.
    const SVGEffects *Effects;

    /// @brief What a `<filter>` laid out in its bounding box is laid out in.
    RectF BoundingBox;

    /// @brief The viewport that percentages in a `<filter>` are of.
    SizeF Viewport;

    /// @brief How many units of the space it's in a CSS pixel is, for the lengths in filter functions.
    float Zoom {1.f};
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#FilterProperty
  KRYS_NODISCARD FilterEffect FilterEffectOn(const FilteredBox &box) noexcept;

  /// @brief How far what a box's `filter` draws reaches, step by step, for what's in @p bounds.
  /// @param[out] region If not null, what takes in every step.
  KRYS_NODISCARD RectF FilteredBounds(const FilteredBox &box, RectF bounds, RectF *region = nullptr) noexcept;

  /// @brief What the `filter` of the SVG element that generated @p fragment is applied to.
  KRYS_NODISCARD FilteredBox FilteredBoxOf(const SVGFragment &fragment) noexcept;

  /// @brief The tightest rectangle around the fill and stroke of what's in @p fragment, in its user space,
  /// as if its strokes had no dashes. Markers aren't part of it.
  /// @see https://svgwg.org/svg2-draft/coords.html#TermStrokeBoundingBox
  KRYS_NODISCARD RectF SVGStrokeBoundingBox(const SVGFragment &fragment) noexcept;

  /// @brief What the clip path, masks and filter of what generated @p fragment take as its object bounding
  /// box: for an element in a `<text>`, that's all of the text's.
  /// @see https://svgwg.org/svg2-draft/text.html#ObjectBoundingBoxUnitsTextObjects
  KRYS_NODISCARD RectF SVGEffectBoxOf(const SVGFragment &fragment) noexcept;

  /// @brief What they take as its stroke bounding box.
  KRYS_NODISCARD RectF SVGEffectStrokeBoxOf(const SVGFragment &fragment) noexcept;

  /// @brief The @p box of @p fragment, in its user space.
  /// @see https://drafts.csswg.org/css-box-4/#typedef-geometry-box
  KRYS_NODISCARD RectF SVGReferenceBoxOf(const SVGFragment &fragment,
                                         css::computed::GeometryBox box) noexcept;

  /// @brief Whether the shape @p fragment paints anything: it's rendered, and isn't hidden.
  KRYS_NODISCARD bool IsSVGShapePainted(const SVGFragment &fragment) noexcept;

  /// @brief The same for the `<image>` @p fragment.
  KRYS_NODISCARD bool IsSVGImagePainted(const SVGFragment &fragment) noexcept;

  /// @brief The union of what @p boundsOf gives for each rendered child of @p fragment, both in its user
  /// space.
  KRYS_NODISCARD RectF UniteSVGChildren(const SVGFragment &fragment,
                                        const Func<RectF(const SVGFragment &)> &boundsOf) noexcept;

  /// @brief @p bounds, of the stroke of the shape @p fragment in the space it's stroked in, with those of the
  /// dots of its subpaths with no length, taken back to its user space and united with its object bounding
  /// box.
  KRYS_NODISCARD RectF UniteSVGStrokeBounds(const SVGFragment &fragment, RectF bounds) noexcept;

  /// @brief The path of the shape @p fragment draws.
  KRYS_NODISCARD Path SVGShapePath(const SVGFragment &fragment) noexcept;

  /// @brief The squares the dots of @p shape take, for its subpaths with no length, in the space it's stroked
  /// in.
  KRYS_NODISCARD List<RectF> SVGZeroLengthSubpathRects(const SVGShape &shape) noexcept;
}
