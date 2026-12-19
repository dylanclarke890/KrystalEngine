/*
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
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

#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Web/SVG/Transform.hpp"

namespace krys::web
{
  /// @brief The difference between two transforms of the same type, which `<animateTransform>` scales by its
  /// progress and adds to its `from` transform.
  class SVGTransformDistance
  {
  private:
    svg::TransformType _type {svg::TransformType::Unknown};
    float _angle {0};
    float _cx {0};
    float _cy {0};
    AffineTransform _transform; // for storing scale, translation or matrix transforms

  public:
    SVGTransformDistance() noexcept = default;

    SVGTransformDistance(const svg::Transform &fromTransform, const svg::Transform &toTransform) noexcept;

    KRYS_NODISCARD SVGTransformDistance ScaledDistance(float scaleFactor) const noexcept;

    KRYS_NODISCARD svg::Transform AddToSVGTransform(const svg::Transform &) const noexcept;

    KRYS_NODISCARD static svg::Transform AddSVGTransforms(const svg::Transform &, const svg::Transform &,
                                                          uint32 repeatCount = 1) noexcept;

    KRYS_NODISCARD float Distance() const noexcept;

  private:
    SVGTransformDistance(svg::TransformType, float angle, float cx, float cy,
                         const AffineTransform &) noexcept;
  };
}
