/*
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2015 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathConsumer.hpp"

namespace krys
{
  class PathMeasure;
}

namespace krys::web
{
  /// @brief Feeds parsed SVG path data (in normalised parsing mode) to a @ref PathMeasure, to measure it or
  /// find a point along it.
  class SVGPathMeasureBuilder final : public SVGPathConsumer
  {
  private:
    PathMeasure &_measure;

  public:
    explicit SVGPathMeasureBuilder(PathMeasure &) noexcept;

    KRYS_NODISCARD bool ContinueConsuming() noexcept final;

  private:
    // Used in UnalteredParsing/NormalizedParsing modes.
    void MoveTo(const PointF &, bool closed, svg::PathCoordinateMode) noexcept final;

    void LineTo(const PointF &, svg::PathCoordinateMode) noexcept final;

    void CurveToCubic(const PointF &, const PointF &, const PointF &, svg::PathCoordinateMode) noexcept final;

    void ClosePath() noexcept final;

    // Normalised parsing makes everything moves, lines, cubic curves and closes.
    void LineToHorizontal(float, svg::PathCoordinateMode) noexcept final
    {
      krys_debug_assert_msg(false, "Unreachable");
    }

    void LineToVertical(float, svg::PathCoordinateMode) noexcept final
    {
      krys_debug_assert_msg(false, "Unreachable");
    }

    void CurveToCubicSmooth(const PointF &, const PointF &, svg::PathCoordinateMode) noexcept final
    {
      krys_debug_assert_msg(false, "Unreachable");
    }

    void CurveToQuadratic(const PointF &, const PointF &, svg::PathCoordinateMode) noexcept final
    {
      krys_debug_assert_msg(false, "Unreachable");
    }

    void CurveToQuadraticSmooth(const PointF &, svg::PathCoordinateMode) noexcept final
    {
      krys_debug_assert_msg(false, "Unreachable");
    }

    void ArcTo(float, float, float, bool, bool, const PointF &, svg::PathCoordinateMode) noexcept final
    {
      krys_debug_assert_msg(false, "Unreachable");
    }
  };
}
