#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"

namespace krys::web
{
  class SVGElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::svg
{
  class LengthContext;
  struct PathSegment;

  /// @brief The property a marker comes from: `marker-start`, `marker-mid` or `marker-end`.
  enum class MarkerPlace : uint8
  {
    Start,
    Mid,
    End,
  };

  consteval MarkerPlace MaxEnumValue(MarkerPlace) noexcept
  {
    return MarkerPlace::End;
  }

  /// @brief A vertex of a shape that a marker goes on.
  struct MarkerPosition
  {
    MarkerPlace Place {MarkerPlace::Start};
    PointF Vertex;

    /// @brief How far round `orient="auto"` turns it, in degrees clockwise.
    float Angle {0};

    KRYS_NODISCARD friend bool operator==(const MarkerPosition &, const MarkerPosition &) noexcept = default;
  };

  /// @brief Where the markers of the path @p segments make go: on each of its vertices, in order. A path of
  /// one vertex has a marker at its start and one at its end there.
  /// @see https://svgwg.org/svg2-draft/painting.html#RenderingMarkers
  KRYS_NODISCARD List<MarkerPosition> MarkerPositions(Span<const PathSegment> segments) noexcept;

  /// @brief Where the markers of @p element go, with @p style and its lengths resolved with @p lengths: none
  /// unless it's a `<path>`, `<line>`, `<polyline>` or `<polygon>`.
  /// @see https://svgwg.org/svg2-draft/painting.html#VertexMarkerProperties
  KRYS_NODISCARD List<MarkerPosition> MarkerPositionsOf(const SVGElement &element,
                                                        const css::ComputedStyle &style,
                                                        const LengthContext &lengths) noexcept;
}
