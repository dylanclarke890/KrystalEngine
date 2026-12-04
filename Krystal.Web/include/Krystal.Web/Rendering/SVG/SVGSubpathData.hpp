/*
 * Copyright (C) 2012 Google, Inc.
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
#include "Krystal.Web/Graphics/Paths/Path.hpp"

namespace krys::web
{
  /// @brief Finds a path's zero length subpaths, which round and square caps draw as dots.
  class SVGSubpathData
  {
  private:
    List<PointF> &_zeroLengthSubpathLocations;
    PointF _lastPoint;
    PointF _movePoint;
    bool _haveSeenMoveOnly {false};
    bool _pathIsZeroLength {false};

  public:
    explicit SVGSubpathData(List<PointF> &zeroLengthSubpathLocations) noexcept
        : _zeroLengthSubpathLocations(zeroLengthSubpathLocations)
    {
    }

    static void UpdateFromPathSegment(SVGSubpathData &subpathFinder, const PathSegment &segment) noexcept
    {
      auto point = [&segment](size_t index)
      {
        return PointF(segment.Points[index].x, segment.Points[index].y);
      };
      switch (segment.Verb)
      {
        case PathVerb::MoveTo:
          if (subpathFinder._pathIsZeroLength && !subpathFinder._haveSeenMoveOnly)
          {
            subpathFinder._zeroLengthSubpathLocations.push_back(subpathFinder._lastPoint);
          }
          subpathFinder._lastPoint = subpathFinder._movePoint = point(0);
          subpathFinder._haveSeenMoveOnly = true;
          subpathFinder._pathIsZeroLength = true;
          break;
        case PathVerb::LineTo:
          if (subpathFinder._lastPoint != point(0))
          {
            subpathFinder._pathIsZeroLength = false;
            subpathFinder._lastPoint = point(0);
          }
          subpathFinder._haveSeenMoveOnly = false;
          break;
        case PathVerb::QuadTo:
          if (subpathFinder._lastPoint != point(0) || point(0) != point(1))
          {
            subpathFinder._pathIsZeroLength = false;
            subpathFinder._lastPoint = point(1);
          }
          subpathFinder._haveSeenMoveOnly = false;
          break;
        case PathVerb::CubicTo:
          if (subpathFinder._lastPoint != point(0) || point(0) != point(1) || point(1) != point(2))
          {
            subpathFinder._pathIsZeroLength = false;
            subpathFinder._lastPoint = point(2);
          }
          subpathFinder._haveSeenMoveOnly = false;
          break;
        case PathVerb::Close:
          if (subpathFinder._pathIsZeroLength)
          {
            subpathFinder._zeroLengthSubpathLocations.push_back(subpathFinder._lastPoint);
          }
          subpathFinder._haveSeenMoveOnly = true; // This is an implicit move for the next element
          subpathFinder._pathIsZeroLength = true; // A new sub-path also starts here
          subpathFinder._lastPoint = subpathFinder._movePoint;
          break;
      }
    }

    void PathIsDone() noexcept
    {
      if (_pathIsZeroLength && !_haveSeenMoveOnly)
      {
        _zeroLengthSubpathLocations.push_back(_lastPoint);
      }
    }
  };
}
