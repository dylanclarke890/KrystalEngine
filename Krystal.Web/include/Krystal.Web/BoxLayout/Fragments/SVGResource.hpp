#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitive.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"

namespace krys::web
{
  class Image;
}

namespace krys::web::layout
{
  struct SVGFragment;

  /// @brief How a `<marker>` goes on the vertices of the shapes that refer to it.
  /// @see https://svgwg.org/svg2-draft/painting.html#MarkerElement
  struct SVGMarker
  {
    /// @brief The point that goes on the vertex, in its viewport.
    PointF ReferencePoint;

    /// @brief The direction it faces, in degrees, or null if that's the path's.
    Maybe<float> Angle;

    /// @brief Whether it faces back along the path at the path's start.
    bool ReversesAtStart {false};

    /// @brief Whether it's scaled by the shape's stroke width.
    bool ScalesWithStroke {true};
  };

  /// @brief What a `<linearGradient>` or `<radialGradient>` paints with.
  /// @see https://svgwg.org/svg2-draft/pservers.html#Gradients
  struct SVGGradient
  {
    Ref<web::Gradient> Gradient;

    /// @brief Whether it's laid out in the bounding box of what it paints, as a unit square, rather than in
    /// its user space.
    bool IsRelativeToBox {true};

    /// @brief Its `gradientTransform`.
    AffineTransform Transform;
  };

  /// @brief What a `<pattern>` repeats, and where.
  /// @see https://svgwg.org/svg2-draft/pservers.html#Patterns
  struct SVGPattern
  {
    /// @brief The pattern whose content it draws: itself, or one it takes after. Null if none has any.
    const SVGFragment *Content {nullptr};

    /// @brief Its first tile, in the user space of what it paints, or as fractions of its bounding box.
    RectF Tile;

    bool IsTileRelativeToBox {true};

    /// @brief Whether its content is laid out in that box, as a unit square, if it has no view box.
    bool IsContentRelativeToBox {false};

    Maybe<RectF> ViewBox;

    svg::PreserveAspectRatio PreserveAspectRatio;

    /// @brief Its `patternTransform`.
    AffineTransform Transform;
  };

  /// @brief How a `<clipPath>` clips: to what the shapes in it fill, together.
  /// @see https://drafts.csswg.org/css-masking-1/#ClipPathElement
  struct SVGClipPath
  {
    /// @brief Whether its content is laid out in the bounding box of what it clips, as a unit square, rather
    /// than in its user space.
    bool IsContentRelativeToBox {false};
  };

  /// @brief How a `<mask>` masks: by the luminance or alpha of its content.
  /// @see https://drafts.csswg.org/css-masking-1/#MaskElement
  struct SVGMask
  {
    /// @brief The region its content is clipped to, in the user space of what it masks, or as fractions of
    /// its bounding box.
    RectF Region;

    bool IsRegionRelativeToBox {true};

    /// @brief Whether its content is laid out in that box, as a unit square.
    bool IsContentRelativeToBox {false};
  };

  /// @brief A rectangle in the user space of what refers to its element, or in fractions of that's bounding
  /// box.
  /// @see https://svgwg.org/svg2-draft/coords.html#ObjectBoundingBoxUnits
  struct SVGRelativeRect
  {
    bool IsRelativeToBox {false};

    /// @brief What its sides are, less what's a percentage of the viewport.
    RectF Lengths;

    /// @brief What parts of the viewport, or box, its sides are besides.
    RectF Fractions;

    /// @brief The rectangle for what has @p box as its bounding box, in a viewport of @p viewport, in its
    /// user space.
    KRYS_NODISCARD RectF In(const RectF &box, SizeF viewport) const noexcept;
  };

  /// @brief The subregion of a filter primitive that has attributes for it.
  /// @see https://drafts.csswg.org/filter-effects-1/#FilterPrimitiveSubRegion
  struct SVGFilterSubregion
  {
    /// @brief The primitive's index among its filter's.
    uint32 Primitive {0};

    SVGRelativeRect Rect;

    /// @brief The sides it has attributes for.
    EnumSet<FilterEffectGeometryFlag> Given;
  };

  /// @brief An image, and where it's drawn.
  struct SVGPlacedImage
  {
    RefPtr<web::Image> Image;

    /// @brief Where all of it goes, which may reach past the rectangle it's put in.
    RectF Rect;

    /// @brief How large it's laid out if it's an SVG image, and what fits its view box in that.
    SizeF ContainerSize;
    svg::PreserveAspectRatio PreserveAspectRatio;

    /// @brief Its URL, whose fragment may name the view that an SVG image shows.
    net::Url Url;
  };

  /// @brief Puts @p image, whose sides are in the ratio @p ratio (or for an SVG image, its view box's sides),
  /// in @p area as @p preserveAspectRatio fits it there. If it has no ratio, it fills that.
  /// @see https://svgwg.org/svg2-draft/embedded.html#ImageElement
  KRYS_NODISCARD SVGPlacedImage PlaceSVGImage(Ref<Image> image, SizeF ratio, const RectF &area,
                                              const svg::PreserveAspectRatio &preserveAspectRatio,
                                              net::Url url) noexcept;

  /// @brief What an `<feImage>` draws: an image, an element, or if it has neither, nothing.
  struct SVGFilterImage
  {
    /// @brief The primitive's index among its filter's.
    uint32 Primitive {0};

    /// @brief The image, and its URL, whose fragment may name the view that an SVG image shows.
    RefPtr<web::Image> Image;
    net::Url Url;

    const SVGFragment *Element {nullptr};
  };

  /// @brief How a `<filter>` filters.
  /// @see https://drafts.csswg.org/filter-effects-1/#FilterElement
  struct SVGFilter
  {
    /// @brief Its primitives, but for what depends on what they filter: its region, their subregions and
    /// what's in @p Images. None if it has no primitives, so what it filters isn't painted.
    Maybe<FilterPrimitiveGraph> Graph;

    /// @brief The region it draws in.
    SVGRelativeRect Region;

    List<SVGFilterSubregion> Subregions;

    List<SVGFilterImage> Images;
  };

  /// @brief What an element that's only painted where it's referred to gives those that refer to it.
  struct SVGResource
  {
    Variant<SVGMarker, SVGGradient, SVGPattern, SVGClipPath, SVGMask, SVGFilter> Value;
  };
}
