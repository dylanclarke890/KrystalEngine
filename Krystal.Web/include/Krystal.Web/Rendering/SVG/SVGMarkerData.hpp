/*
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include <array>
#include <cmath>

namespace krys::web
{
  enum SVGMarkerType : uint8
  {
    StartMarker,
    MidMarker,
    EndMarker,
  };

  /// @brief Where a marker is drawn on a path, and at what angle.
  struct MarkerPosition
  {
    MarkerPosition(SVGMarkerType useType, const PointF &useOrigin, float useAngle) noexcept
        : Type(useType), Origin(useOrigin), Angle(useAngle)
    {
    }

    SVGMarkerType Type;
    PointF Origin;
    float Angle;
  };

  /// @brief Collects the marker positions of a path, element by element.
  class SVGMarkerData
  {
  private:
    List<MarkerPosition> &_positions;
    uint32 _elementIndex {0};
    PointF _origin;
    PointF _subpathStart;
    std::array<PointF, 2> _inslopePoints;
    std::array<PointF, 2> _outslopePoints;
    bool _reverseStart;
    bool _previousWasMoveTo {false};

  public:
    SVGMarkerData(List<MarkerPosition> &positions, bool reverseStart) noexcept
        : _positions(positions), _reverseStart(reverseStart)
    {
    }

    static void UpdateFromPathSegment(SVGMarkerData &markerData, const PathSegment &segment) noexcept
    {
      // First update the outslope for the previous element.
      if (segment.Verb != PathVerb::MoveTo)
      {
        markerData.UpdateOutslope(markerData.FirstPoint(segment));
      }

      // Record the marker for the previous element.
      if (markerData._elementIndex > 0)
      {
        SVGMarkerType markerType = markerData._elementIndex == 1 ? StartMarker : MidMarker;
        SVGMarkerType markerTypeForOrientation;
        if (markerData._previousWasMoveTo)
        {
          markerTypeForOrientation = StartMarker;
        }
        else if (segment.Verb == PathVerb::MoveTo)
        {
          markerTypeForOrientation = EndMarker;
        }
        else
        {
          markerTypeForOrientation = markerType;
        }
        markerData._positions.emplace_back(markerType, markerData._origin,
                                           markerData.CurrentAngle(markerTypeForOrientation));
      }

      // Update our marker data for this element.
      markerData.UpdateMarkerDataForPathSegment(segment);
      markerData._previousWasMoveTo = segment.Verb == PathVerb::MoveTo;
      ++markerData._elementIndex;
    }

    void PathIsDone() noexcept
    {
      _positions.emplace_back(EndMarker, _origin, CurrentAngle(EndMarker));
    }

  private:
    KRYS_NODISCARD float CurrentAngle(SVGMarkerType type) const noexcept
    {
      // For details of this calculation, see:
      // http://www.w3.org/TR/SVG/single-page.html#painting-MarkerElement
      PointF inSlope(_inslopePoints[1] - _inslopePoints[0]);
      PointF outSlope(_outslopePoints[1] - _outslopePoints[0]);

      double inAngle = rad2deg(static_cast<double>(inSlope.SlopeAngleRadians()));
      double outAngle = rad2deg(static_cast<double>(outSlope.SlopeAngleRadians()));

      switch (type)
      {
        case StartMarker:
        {
          if (_reverseStart)
          {
            return static_cast<float>(outAngle - 180);
          }
          return static_cast<float>(outAngle);
        }
        case MidMarker:
        {
          // WK193015: Prevent bugs due to angles being non-continuous.
          if (std::abs(inAngle - outAngle) > 180)
          {
            inAngle += 360;
          }
          return static_cast<float>((inAngle + outAngle) / 2);
        }
        case EndMarker:
        {
          return static_cast<float>(inAngle);
        }
      }

      krys_assert_msg(false, "Not reached");
      return 0;
    }

    void UpdateOutslope(const PointF &point) noexcept
    {
      _outslopePoints[0] = _origin;
      _outslopePoints[1] = point;
    }

    void UpdateInslope(const PointF &point) noexcept
    {
      _inslopePoints[0] = _origin;
      _inslopePoints[1] = point;
    }

    KRYS_NODISCARD static PointF SegmentPoint(const PathSegment &segment, size_t index) noexcept
    {
      return {segment.Points[index].x, segment.Points[index].y};
    }

    /// @brief Where @p segment first heads: its first point, or for a close (a line back to the subpath's
    /// start, with no points of its own) the subpath's start.
    KRYS_NODISCARD PointF FirstPoint(const PathSegment &segment) const noexcept
    {
      return segment.Verb == PathVerb::Close ? _subpathStart : SegmentPoint(segment, 0);
    }

    void UpdateMarkerDataForPathSegment(const PathSegment &segment) noexcept
    {
      switch (segment.Verb)
      {
        case PathVerb::QuadTo:
        {
          // FIXME: https://bugs.webkit.org/show_bug.cgi?id=33115 (quadratic curves not handled for <marker>)
          _origin = SegmentPoint(segment, 1);
          break;
        }
        case PathVerb::CubicTo:
        {
          _inslopePoints[0] = SegmentPoint(segment, 1);
          _inslopePoints[1] = SegmentPoint(segment, 2);
          _origin = SegmentPoint(segment, 2);
          break;
        }
        case PathVerb::MoveTo:
        {
          _subpathStart = SegmentPoint(segment, 0);
          UpdateInslope(_subpathStart);
          _origin = _subpathStart;
          break;
        }
        case PathVerb::LineTo:
        {
          UpdateInslope(SegmentPoint(segment, 0));
          _origin = SegmentPoint(segment, 0);
          break;
        }
        case PathVerb::Close:
        {
          UpdateInslope(_subpathStart);
          _origin = _subpathStart;
          _subpathStart = PointF();
          break;
        }
      }
    }
  };
}
