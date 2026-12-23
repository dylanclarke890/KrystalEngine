#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"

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

  /// @brief What an element that's only painted where it's referred to gives those that refer to it.
  struct SVGResource
  {
    Variant<SVGMarker, SVGGradient, SVGPattern, SVGClipPath, SVGMask> Value;
  };
}
