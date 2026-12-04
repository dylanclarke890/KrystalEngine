/*
 * Copyright (C) 2004, 2005, 2006, 2007, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005 Rob Buis <buis@kde.org>
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2015 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Svg/Internals/SVGPathMeasureBuilder.hpp"
#include "Krystal.Web/Graphics/Paths/PathMeasure.hpp"

namespace krys::web
{
  SVGPathMeasureBuilder::SVGPathMeasureBuilder(PathMeasure &measure) noexcept : _measure(measure)
  {
  }

  void SVGPathMeasureBuilder::MoveTo(const PointF &point, bool, svg::PathCoordinateMode) noexcept
  {
    (void)_measure.Add({PathElement::Type::MoveToPoint, {point}});
  }

  void SVGPathMeasureBuilder::LineTo(const PointF &point, svg::PathCoordinateMode) noexcept
  {
    (void)_measure.Add({PathElement::Type::AddLineToPoint, {point}});
  }

  void SVGPathMeasureBuilder::CurveToCubic(const PointF &controlPoint1, const PointF &controlPoint2,
                                           const PointF &point, svg::PathCoordinateMode) noexcept
  {
    (void)_measure.Add({PathElement::Type::AddCurveToPoint, {controlPoint1, controlPoint2, point}});
  }

  void SVGPathMeasureBuilder::ClosePath() noexcept
  {
    (void)_measure.Add({PathElement::Type::CloseSubpath, {}});
  }

  bool SVGPathMeasureBuilder::ContinueConsuming() noexcept
  {
    return !_measure.Found();
  }
}
