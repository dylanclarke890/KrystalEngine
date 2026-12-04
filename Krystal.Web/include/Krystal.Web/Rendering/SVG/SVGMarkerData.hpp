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
#include "Krystal.Core/Types/Maybe.hpp"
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
  /// @see https://svgwg.org/svg2-draft/painting.html#RenderingMarkers
  class SVGMarkerData
  {
  private:
    List<MarkerPosition> &_positions;
    uint32 _elementIndex {0};
    PointF _origin;
    PointF _subpathStart;
    std::array<PointF, 2> _inslopePoints;
    std::array<PointF, 2> _outslopePoints;
    /// @brief The slope out of the current subpath's start, along its first segment.
    std::array<PointF, 2> _subpathOutslopePoints;
    /// @brief The marker at the current subpath's start, which turns if the subpath closes.
    Maybe<size_t> _subpathStartMarker;
    bool _reverseStart;
    bool _previousWasMoveTo {false};
    bool _previousWasClose {false};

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
        if (segment.Verb == PathVerb::Close && markerData._origin == markerData._subpathStart)
        {
          // A zero-length close is passed over: the way on from it is along the subpath's first segment.
          markerData._outslopePoints = markerData._subpathOutslopePoints;
        }
        else
        {
          markerData.UpdateOutslope(markerData.FirstPoint(segment));
        }
        if (markerData._previousWasMoveTo)
        {
          markerData._subpathOutslopePoints = markerData._outslopePoints;
        }
      }

      // Record the marker for the previous element.
      if (markerData._elementIndex > 0)
      {
        SVGMarkerType markerType = markerData._elementIndex == 1 ? StartMarker : MidMarker;
        float angle = 0;
        if (markerData._previousWasMoveTo)
        {
          markerData._subpathStartMarker = markerData._positions.size();
          angle = markerData.CurrentAngle(StartMarker);
        }
        else if (markerData._previousWasClose)
        {
          angle = markerData.ClosedSubpathAngle();
        }
        else if (segment.Verb == PathVerb::MoveTo)
        {
          angle = markerData.CurrentAngle(EndMarker);
        }
        else
        {
          angle = markerData.CurrentAngle(markerType);
        }
        markerData._positions.emplace_back(markerType, markerData._origin, angle);
      }

      // Update our marker data for this element.
      markerData.UpdateMarkerDataForPathSegment(segment);
      markerData._previousWasClose = segment.Verb == PathVerb::Close && !markerData._previousWasMoveTo;
      markerData._previousWasMoveTo = segment.Verb == PathVerb::MoveTo;
      ++markerData._elementIndex;
    }

    void PathIsDone() noexcept
    {
      _positions.emplace_back(EndMarker, _origin,
                              _previousWasClose ? ClosedSubpathAngle() : CurrentAngle(EndMarker));
    }

  private:
    /// @brief A slope's direction, in degrees.
    KRYS_NODISCARD static double SlopeAngle(const std::array<PointF, 2> &slope) noexcept
    {
      PointF delta(slope[1] - slope[0]);
      return rad2deg(static_cast<double>(delta.SlopeAngleRadians()));
    }

    /// @brief The direction half way between @p inAngle and @p outAngle.
    KRYS_NODISCARD static float Bisect(double inAngle, double outAngle) noexcept
    {
      // WK193015: Prevent bugs due to angles being non-continuous.
      if (std::abs(inAngle - outAngle) > 180)
      {
        inAngle += 360;
      }
      return static_cast<float>((inAngle + outAngle) / 2);
    }

    KRYS_NODISCARD float CurrentAngle(SVGMarkerType type) const noexcept
    {
      double inAngle = SlopeAngle(_inslopePoints);
      double outAngle = SlopeAngle(_outslopePoints);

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
        case MidMarker: return Bisect(inAngle, outAngle);
        case EndMarker: return static_cast<float>(inAngle);
      }

      krys_assert_msg(false, "Not reached");
      return 0;
    }

    /// @brief The direction at a closed subpath's start and end, where its closing line joins its first
    /// segment: half way between them, as at any vertex that isn't the end of an open subpath.
    KRYS_NODISCARD float ClosedSubpathAngle() const noexcept
    {
      return Bisect(SlopeAngle(_inslopePoints), SlopeAngle(_subpathOutslopePoints));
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
          _subpathStartMarker = null;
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
          // A zero-length close is passed over: its direction is the next segment's, the subpath's first.
          if (_origin == _subpathStart)
          {
            _inslopePoints = _subpathOutslopePoints;
          }
          else
          {
            UpdateInslope(_subpathStart);
          }
          _origin = _subpathStart;
          // The start, where the closing line joins the first segment, turns half way between them.
          if (!_previousWasMoveTo && _subpathStartMarker)
          {
            auto &marker = _positions[*_subpathStartMarker];
            marker.Angle = ClosedSubpathAngle();
            if (marker.Type == StartMarker && _reverseStart)
            {
              marker.Angle -= 180;
            }
          }
          _subpathStartMarker = null;
          break;
        }
      }
    }
  };
}
