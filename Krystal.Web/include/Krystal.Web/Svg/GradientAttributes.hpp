/*
 * Copyright (C) 2006 Nikolas Zimmermann <zimmermann@kde.org>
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
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Paint/Gradient.hpp"
#include "Krystal.Web/Svg/Elements/SVGGradientElement.hpp"
#include "Krystal.Web/Svg/SVGUnitTypes.hpp"

namespace krys::web::svg
{
  /// @brief A gradient's attributes, collected from it and the gradients it references.
  struct GradientAttributes
  {
  private:
    // Properties
    AffineTransform _gradientTransform;
    List<GradientStop> _stops;

    SVGSpreadMethodType _spreadMethod {SVGSpreadMethodPad};
    SVGUnitTypes::SVGUnitType _gradientUnits {SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX};

    // Property states
    bool _spreadMethodSet : 1 {false};
    bool _gradientUnitsSet : 1 {false};
    bool _gradientTransformSet : 1 {false};

  public:
    KRYS_NODISCARD SVGSpreadMethodType SpreadMethod() const noexcept
    {
      return _spreadMethod;
    }

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType GradientUnits() const noexcept
    {
      return _gradientUnits;
    }

    KRYS_NODISCARD const AffineTransform &GradientTransform() const noexcept
    {
      return _gradientTransform;
    }

    KRYS_NODISCARD const List<GradientStop> &Stops() const noexcept
    {
      return _stops;
    }

    void SetSpreadMethod(SVGSpreadMethodType value) noexcept
    {
      _spreadMethod = value;
      _spreadMethodSet = true;
    }

    void SetGradientUnits(SVGUnitTypes::SVGUnitType unitType) noexcept
    {
      _gradientUnits = unitType;
      _gradientUnitsSet = true;
    }

    void SetGradientTransform(const AffineTransform &value) noexcept
    {
      _gradientTransform = value;
      _gradientTransformSet = true;
    }

    void SetStops(List<GradientStop> value) noexcept
    {
      _stops = krys::move(value);
    }

    KRYS_NODISCARD bool HasSpreadMethod() const noexcept
    {
      return _spreadMethodSet;
    }

    KRYS_NODISCARD bool HasGradientUnits() const noexcept
    {
      return _gradientUnitsSet;
    }

    KRYS_NODISCARD bool HasGradientTransform() const noexcept
    {
      return _gradientTransformSet;
    }

    KRYS_NODISCARD bool HasStops() const noexcept
    {
      return !_stops.empty();
    }
  };
}
