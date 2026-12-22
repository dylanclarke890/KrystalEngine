#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Rendering/SVG/SVGMarkerData.hpp"

namespace krys::web::layout
{
  class BoxTree;
  class ElementBox;
  struct SVGFragment;
  struct SVGResource;

  enum class SVGFragmentType : uint8
  {
    /// @brief The outermost `<svg>`'s content.
    Root,

    /// @brief A group of other fragments: a `<g>`, `<a>`, `<switch>` or `<use>`.
    Container,

    /// @brief An inner `<svg>`, which establishes a viewport.
    Viewport,

    /// @brief An element whose content is only painted where it's referred to, such as `<defs>` or a
    /// `<clipPath>`.
    Hidden,
    Shape,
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
    List<MarkerPosition> MarkerPositions;
  };

  /// @brief The fragments a shape refers to, each null if it refers to none that it can use.
  /// @see https://svgwg.org/svg2-draft/linking.html#TermInvalidReference
  struct SVGReferences
  {
    /// @brief The gradients or patterns it's painted with.
    const SVGFragment *Fill {nullptr};

    const SVGFragment *Stroke {nullptr};

    const SVGFragment *MarkerStart {nullptr};

    const SVGFragment *MarkerMid {nullptr};

    const SVGFragment *MarkerEnd {nullptr};

    KRYS_NODISCARD bool operator==(const SVGReferences &) const noexcept = default;
  };

  /// @brief An SVG element's fragment, laid out in its own user space.
  struct SVGFragment
  {
    CheckedPtr<const ElementBox> GeneratingBox;

    SVGFragmentType Type {SVGFragmentType::Container};

    /// @brief What takes its user space to its parent's, or for the outermost `<svg>`'s, to its border box.
    AffineTransform Transform;

    /// @brief An `<svg>`'s or `<marker>`'s viewport, in its parent's user space (or for the outermost
    /// `<svg>`, relative to its border box, less the zoom).
    RectF Viewport;

    /// @brief Whether an `<svg>` or `<marker>` paints nothing, as its view box is empty.
    bool HasEmptyViewBox {false};

    /// @brief The tightest rectangle around the fill of what's in it, or null if there's nothing in it that's
    /// rendered.
    /// @see https://svgwg.org/svg2-draft/coords.html#TermObjectBoundingBox
    Maybe<RectF> ObjectBoundingBox;

    SVGShape Shape;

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

  /// @brief The tightest rectangle around the fill and stroke of what's in @p fragment, in its user space,
  /// as if its strokes had no dashes. Markers aren't part of it.
  /// @see https://svgwg.org/svg2-draft/coords.html#TermStrokeBoundingBox
  KRYS_NODISCARD RectF SVGStrokeBoundingBox(const SVGFragment &fragment) noexcept;

  /// @brief Whether the outlines of what's in a fragment are part of its bounds.
  enum class SVGInnerOutlines : bool
  {
    Exclude,
    Include,
  };

  /// @brief A rectangle around everything @p fragment paints, in its user space: larger than it needs be
  /// around strokes, whose exact bounds take longer to find. Its own outline is outside it.
  KRYS_NODISCARD RectF SVGInkBounds(const SVGFragment &fragment,
                                    SVGInnerOutlines outlines = SVGInnerOutlines::Include) noexcept;

  /// @brief The path of the shape @p fragment draws.
  KRYS_NODISCARD Path SVGShapePath(const SVGFragment &fragment) noexcept;

  /// @brief The squares the dots of @p shape take, for its subpaths with no length, in the space it's stroked
  /// in.
  KRYS_NODISCARD List<RectF> SVGZeroLengthSubpathRects(const SVGShape &shape) noexcept;
}
