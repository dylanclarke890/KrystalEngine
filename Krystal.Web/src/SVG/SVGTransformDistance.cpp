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

#include "Krystal.Web/SVG/SVGTransformDistance.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include <cmath>

namespace krys::web
{
  SVGTransformDistance::SVGTransformDistance(svg::TransformType type, float angle, float cx, float cy,
                                             const AffineTransform &transform) noexcept
      : _type(type), _angle(angle), _cx(cx), _cy(cy), _transform(transform)
  {
  }

  SVGTransformDistance::SVGTransformDistance(const svg::Transform &fromTransform,
                                             const svg::Transform &toTransform) noexcept
      : _type(fromTransform.Type())
  {
    krys_debug_assert(_type == toTransform.Type());

    switch (_type)
    {
      case svg::TransformType::Matrix:
        krys_debug_assert_msg(false, "Matrix transforms aren't animated by distance");
        KRYS_FALLTHROUGH;
      case svg::TransformType::Unknown: break;
      case svg::TransformType::Rotate:
      {
        SizeF centerDistance = toTransform.RotationCenter() - fromTransform.RotationCenter();
        _angle = toTransform.Angle() - fromTransform.Angle();
        _cx = centerDistance.Width();
        _cy = centerDistance.Height();
        break;
      }
      case svg::TransformType::Translate:
      {
        SizeF translationDistance = toTransform.Translate() - fromTransform.Translate();
        _transform.Translate(translationDistance.Width(), translationDistance.Height());
        break;
      }
      case svg::TransformType::Scale:
      {
        float scaleX = toTransform.Scale().Width() - fromTransform.Scale().Width();
        float scaleY = toTransform.Scale().Height() - fromTransform.Scale().Height();
        _transform.ScaleNonUniform(scaleX, scaleY);
        break;
      }
      case svg::TransformType::SkewX:
      case svg::TransformType::SkewY: _angle = toTransform.Angle() - fromTransform.Angle(); break;
    }
  }

  SVGTransformDistance SVGTransformDistance::ScaledDistance(float scaleFactor) const noexcept
  {
    switch (_type)
    {
      case svg::TransformType::Matrix:
        krys_debug_assert_msg(false, "Matrix transforms aren't animated by distance");
        KRYS_FALLTHROUGH;
      case svg::TransformType::Unknown: return {};
      case svg::TransformType::Rotate:
        return {_type, _angle * scaleFactor, _cx * scaleFactor, _cy * scaleFactor, AffineTransform()};
      case svg::TransformType::Scale:
        return {_type, _angle * scaleFactor, _cx * scaleFactor, _cy * scaleFactor,
                AffineTransform(_transform).Scale(scaleFactor)};
      case svg::TransformType::Translate:
      {
        AffineTransform newTransform(_transform);
        newTransform.SetE(_transform.E() * scaleFactor);
        newTransform.SetF(_transform.F() * scaleFactor);
        return {_type, 0, 0, 0, newTransform};
      }
      case svg::TransformType::SkewX:
      case svg::TransformType::SkewY:
        return {_type, _angle * scaleFactor, _cx * scaleFactor, _cy * scaleFactor, AffineTransform()};
    }

    krys_unreachable();
  }

  svg::Transform SVGTransformDistance::AddSVGTransforms(const svg::Transform &first,
                                                        const svg::Transform &second,
                                                        uint32 repeatCount) noexcept
  {
    krys_debug_assert(first.Type() == second.Type());

    svg::Transform transform;
    auto repeat = static_cast<float>(repeatCount);

    switch (first.Type())
    {
      case svg::TransformType::Matrix:
        krys_debug_assert_msg(false, "Matrix transforms aren't animated by distance");
        KRYS_FALLTHROUGH;
      case svg::TransformType::Unknown: return {};
      case svg::TransformType::Rotate:
      {
        transform.SetRotate(first.Angle() + second.Angle() * repeat,
                            first.RotationCenter().X() + second.RotationCenter().X() * repeat,
                            first.RotationCenter().Y() + second.RotationCenter().Y() * repeat);
        return transform;
      }
      case svg::TransformType::Translate:
      {
        float dx = first.Translate().X() + second.Translate().X() * repeat;
        float dy = first.Translate().Y() + second.Translate().Y() * repeat;
        transform.SetTranslate(dx, dy);
        return transform;
      }
      case svg::TransformType::Scale:
      {
        SizeF scale = second.Scale();
        scale.Scale(repeat);
        scale += first.Scale();
        transform.SetScale(scale.Width(), scale.Height());
        return transform;
      }
      case svg::TransformType::SkewX:
        transform.SetSkewX(first.Angle() + second.Angle() * repeat);
        return transform;
      case svg::TransformType::SkewY:
        transform.SetSkewY(first.Angle() + second.Angle() * repeat);
        return transform;
    }

    krys_unreachable();
  }

  svg::Transform SVGTransformDistance::AddToSVGTransform(const svg::Transform &transform) const noexcept
  {
    krys_debug_assert(_type == transform.Type() || !transform.IsValid());

    svg::Transform newTransform(transform);

    switch (_type)
    {
      case svg::TransformType::Matrix:
        krys_debug_assert_msg(false, "Matrix transforms aren't animated by distance");
        KRYS_FALLTHROUGH;
      case svg::TransformType::Unknown: return {};
      case svg::TransformType::Translate:
      {
        PointF translation = transform.Translate();
        translation += SizeF::NarrowPrecision(_transform.E(), _transform.F());
        newTransform.SetTranslate(translation.X(), translation.Y());
        return newTransform;
      }
      case svg::TransformType::Scale:
      {
        SizeF scale = transform.Scale();
        scale += SizeF::NarrowPrecision(_transform.A(), _transform.D());
        newTransform.SetScale(scale.Width(), scale.Height());
        return newTransform;
      }
      case svg::TransformType::Rotate:
      {
        PointF center = transform.RotationCenter();
        newTransform.SetRotate(transform.Angle() + _angle, center.X() + _cx, center.Y() + _cy);
        return newTransform;
      }
      case svg::TransformType::SkewX: newTransform.SetSkewX(transform.Angle() + _angle); return newTransform;
      case svg::TransformType::SkewY: newTransform.SetSkewY(transform.Angle() + _angle); return newTransform;
    }

    krys_unreachable();
  }

  float SVGTransformDistance::Distance() const noexcept
  {
    switch (_type)
    {
      case svg::TransformType::Matrix:
        krys_debug_assert_msg(false, "Matrix transforms aren't animated by distance");
        KRYS_FALLTHROUGH;
      case svg::TransformType::Unknown: return 0;
      case svg::TransformType::Rotate:  return std::hypot(_angle, _cx, _cy);
      case svg::TransformType::Scale:   return static_cast<float>(std::hypot(_transform.A(), _transform.D()));
      case svg::TransformType::Translate:
        return static_cast<float>(std::hypot(_transform.E(), _transform.F()));
      case svg::TransformType::SkewX:
      case svg::TransformType::SkewY: return _angle;
    }

    krys_unreachable();
  }
}
