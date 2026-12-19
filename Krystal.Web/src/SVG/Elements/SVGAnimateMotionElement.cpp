/*
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2008 Apple Inc. All rights reserved.
 * Copyright (C) 2013 Google Inc. All rights reserved.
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

#include "Krystal.Web/SVG/Elements/SVGAnimateMotionElement.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Paint/PathMeasure.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/SVGPathData.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGMPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPathElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/PathData.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  SVGAnimateMotionElement::SVGAnimateMotionElement(Document &document) noexcept
      : SVGAnimationElement(document, svg::ElementInterface::AnimateMotion)
  {
    SetCalcMode(svg::CalcMode::Paced);
  }

  bool SVGAnimateMotionElement::HasValidAttributeType() const noexcept
  {
    RefPtr targetElement = ShareRefPtr(TargetElement());
    if (!targetElement)
    {
      return false;
    }

    // We don't have a special attribute name to verify the animation type. Check the element name instead.
    if (!Is<SVGGraphicsElement>(*targetElement))
    {
      return false;
    }
    // Spec: SVG 1.1 section 19.2.15
    // FIXME: svgTag is missing. Needs to be checked, if transforming <svg> could cause problems.
    switch (targetElement->Interface())
    {
      case svg::ElementInterface::G:
      case svg::ElementInterface::Defs:
      case svg::ElementInterface::Use:
      case svg::ElementInterface::Image:
      case svg::ElementInterface::Switch:
      case svg::ElementInterface::Path:
      case svg::ElementInterface::Rect:
      case svg::ElementInterface::Circle:
      case svg::ElementInterface::Ellipse:
      case svg::ElementInterface::Line:
      case svg::ElementInterface::Polyline:
      case svg::ElementInterface::Polygon:
      case svg::ElementInterface::Text:
      case svg::ElementInterface::ClipPath:
      case svg::ElementInterface::Mask:
      case svg::ElementInterface::A:
      case svg::ElementInterface::ForeignObject:
      {
        return true;
      }
      default:
      {
        return false;
      }
    }
  }

  bool SVGAnimateMotionElement::HasValidAttributeName() const noexcept
  {
    // AnimateMotion does not use attributeName so it is always valid.
    return true;
  }

  void SVGAnimateMotionElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                 Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::PathAttr())
    {
      _path = svg::PathData(value.value_or(DOMStringView {})).ToPath();
      UpdateAnimationPath();
    }

    SVGAnimationElement::AttributeChanged(name, oldValue, value);
  }

  SVGAnimateMotionElement::RotateMode SVGAnimateMotionElement::GetRotateMode() const noexcept
  {
    auto rotate = AttributeValue(SVGNames::RotateAttr());
    if (rotate == DOMStringView {u8"auto"})
    {
      return RotateAuto;
    }
    if (rotate == DOMStringView {u8"auto-reverse"})
    {
      return RotateAutoReverse;
    }
    return RotateAngle;
  }

  void SVGAnimateMotionElement::UpdateAnimationPath() noexcept
  {
    _animationPath = Path();
    bool foundMPath = false;

    for (auto *child = FirstChild(); child; child = child->NextSibling())
    {
      auto *mPath = DynamicDowncast<SVGMPathElement>(child);
      if (!mPath)
      {
        continue;
      }
      if (RefPtr pathElement = mPath->PathElement())
      {
        _animationPath = PathFromGraphicsElement(*pathElement);
        foundMPath = true;
        break;
      }
    }

    if (!foundMPath && AttributeValue(SVGNames::PathAttr()))
    {
      _animationPath = _path;
    }

    UpdateAnimationMode();
  }

  void SVGAnimateMotionElement::StartAnimation() noexcept
  {
    if (!HasValidAttributeType())
    {
      return;
    }
    RefPtr targetElement = ShareRefPtr(TargetElement());
    if (!targetElement)
    {
      return;
    }
    if (auto *transform = targetElement->EnsureSupplementalTransform())
    {
      transform->MakeIdentity();
    }
  }

  void SVGAnimateMotionElement::StopAnimation(SVGElement *targetElement) noexcept
  {
    if (!targetElement)
    {
      return;
    }
    if (auto *transform = targetElement->EnsureSupplementalTransform())
    {
      transform->MakeIdentity();
    }
    ApplyResultsToTarget();
  }

  bool SVGAnimateMotionElement::SetFromAndToValues(DOMStringView fromString, DOMStringView toString) noexcept
  {
    _toPointAtEndOfDuration = {};
    _fromPoint = svg::ParsePoint(fromString).value_or(PointF {});
    _toPoint = svg::ParsePoint(toString).value_or(PointF {});
    return true;
  }

  bool SVGAnimateMotionElement::SetFromAndByValues(DOMStringView fromString, DOMStringView byString) noexcept
  {
    _toPointAtEndOfDuration = {};
    if (GetAnimationMode() == svg::AnimationMode::By && !IsAdditive())
    {
      return false;
    }
    _fromPoint = svg::ParsePoint(fromString).value_or(PointF {});
    auto byPoint = svg::ParsePoint(byString).value_or(PointF {});
    _toPoint = PointF(_fromPoint.X() + byPoint.X(), _fromPoint.Y() + byPoint.Y());
    return true;
  }

  bool SVGAnimateMotionElement::SetToAtEndOfDurationValue(DOMStringView toAtEndOfDurationString) noexcept
  {
    _toPointAtEndOfDuration = svg::ParsePoint(toAtEndOfDurationString).value_or(PointF {});
    return true;
  }

  void SVGAnimateMotionElement::BuildTransformForProgress(AffineTransform *transform,
                                                          float percentage) const noexcept
  {
    krys_debug_assert(!_animationPath.IsEmpty());

    float positionOnPath = _animationPath.Length() * percentage;
    auto measure = _animationPath.MeasureAtLength(positionOnPath);
    if (!measure.Found())
    {
      return;
    }

    const PointF position(measure.Point().x, measure.Point().y);
    transform->Translate(position);
  }

  void SVGAnimateMotionElement::CalculateAnimatedValue(float percentage, uint32 repeatCount) noexcept
  {
    RefPtr targetElement = ShareRefPtr(TargetElement());
    if (!targetElement)
    {
      return;
    }

    auto *transform = targetElement->EnsureSupplementalTransform();
    if (!transform)
    {
      return;
    }

    if (!IsAdditive())
    {
      transform->MakeIdentity();
    }

    if (GetAnimationMode() != svg::AnimationMode::Path)
    {
      PointF toPointAtEndOfDuration = _toPoint;
      if (IsAccumulated() && repeatCount && _toPointAtEndOfDuration)
      {
        toPointAtEndOfDuration = *_toPointAtEndOfDuration;
      }

      float animatedX = 0;
      AnimateAdditiveNumber(percentage, repeatCount, _fromPoint.X(), _toPoint.X(), toPointAtEndOfDuration.X(),
                            animatedX);

      float animatedY = 0;
      AnimateAdditiveNumber(percentage, repeatCount, _fromPoint.Y(), _toPoint.Y(), toPointAtEndOfDuration.Y(),
                            animatedY);

      transform->Translate(animatedX, animatedY);
      return;
    }

    BuildTransformForProgress(transform, percentage);

    // Handle accumulate="sum".
    if (IsAccumulated() && repeatCount)
    {
      for (uint32 i = 0; i < repeatCount; ++i)
      {
        BuildTransformForProgress(transform, 1);
      }
    }
    float positionOnPath = _animationPath.Length() * percentage;
    auto measure = _animationPath.MeasureAtLength(positionOnPath);

    // The 'angle' below is in 'degrees'.
    float angle = measure.Angle();
    RotateMode rotateMode = GetRotateMode();
    if (rotateMode != RotateAuto && rotateMode != RotateAutoReverse)
    {
      return;
    }
    if (rotateMode == RotateAutoReverse)
    {
      angle += 180;
    }
    transform->Rotate(angle);
  }

  void SVGAnimateMotionElement::ApplyResultsToTarget() noexcept
  {
    // We accumulate to the target element transform list so there is not much to do here.
    RefPtr targetElement = ShareRefPtr(TargetElement());
    if (!targetElement)
    {
      return;
    }

    auto updateTargetElement = [](SVGElement &element)
    {
      if (auto *renderer = element.Renderer())
      {
        renderer->SetNeedsTransformUpdate();
      }
      element.UpdateSVGRendererForElementChange();
    };

    updateTargetElement(*targetElement);

    auto *targetSupplementalTransform = targetElement->EnsureSupplementalTransform();
    if (!targetSupplementalTransform)
    {
      return;
    }

    // ...except in case where we have additional instances in <use> trees.
    for (auto &instance : targetElement->Instances())
    {
      auto *transform = instance->EnsureSupplementalTransform();
      if (!transform || *transform == *targetSupplementalTransform)
      {
        continue;
      }
      *transform = *targetSupplementalTransform;
      updateTargetElement(*instance);
    }
  }

  Maybe<float> SVGAnimateMotionElement::CalculateDistance(DOMStringView fromString,
                                                          DOMStringView toString) noexcept
  {
    auto from = svg::ParsePoint(fromString);
    if (!from)
    {
      return {};
    }
    auto to = svg::ParsePoint(toString);
    if (!to)
    {
      return {};
    }
    return (*to - *from).DiagonalLength();
  }

  void SVGAnimateMotionElement::UpdateAnimationMode() noexcept
  {
    if (!_animationPath.IsEmpty())
    {
      SetAnimationMode(svg::AnimationMode::Path);
    }
    else
    {
      SVGAnimationElement::UpdateAnimationMode();
    }
  }

  void SVGAnimateMotionElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    // NOTE: The hook doesn't say what changed, so the path is rebuilt for any change (only removals can
    // change it: an inserted <mpath> updates the path itself once it's connected).
    UpdateAnimationPath();
  }
}
