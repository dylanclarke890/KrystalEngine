#include "Krystal.Web/SVG/Elements/SVGAnimateMotionElement.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Paint/PathMeasure.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/SVGPathData.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGMPathElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/PathData.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include <cmath>
#include <numbers>

namespace krys::web
{
  SVGAnimateMotionElement::SVGAnimateMotionElement(Document &document) noexcept
      : SVGAnimationElement(document, svg::ElementInterface::AnimateMotion)
  {
    // calcMode's initial value is paced for animateMotion.
    SetCalcMode(svg::CalcMode::Paced);
  }

  void SVGAnimateMotionElement::UpdateAnimationPath() noexcept
  {
    // An <mpath> child overrides the path attribute, which overrides values, from, to and by.
    _motionPath = Path();
    bool found = false;
    for (auto *child = FirstChild(); child && !found; child = child->NextSibling())
    {
      auto *mpath = DynamicDowncast<SVGMPathElement>(child);
      if (RefPtr path = mpath ? mpath->ShapeElement() : nullptr)
      {
        _motionPath = PathFromGraphicsElement(*path);
        found = true;
      }
    }
    if (!found && AttributeValue(SVGNames::PathAttr()))
    {
      _motionPath = _pathAttribute;
    }
    UpdateAnimationMode();
  }

  void SVGAnimateMotionElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                                 Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::PathAttr())
    {
      _pathAttribute = svg::PathData(value.value_or(DOMStringView {})).ToPath();
      UpdateAnimationPath();
    }
    else if (name == SVGNames::RotateAttr())
    {
      // auto | auto-reverse | <number>, initially 0.
      _rotateAngle = 0;
      if (value == u8"auto")
      {
        _rotateMode = RotateMode::Auto;
      }
      else if (value == u8"auto-reverse")
      {
        _rotateMode = RotateMode::AutoReverse;
      }
      else
      {
        _rotateMode = RotateMode::Angle;
        _rotateAngle = svg::NumberFromAttribute(value, 0);
      }
    }
    SVGAnimationElement::AttributeChanged(name, oldValue, value);
  }

  void SVGAnimateMotionElement::OnChildrenChanged() noexcept
  {
    SVGElement::OnChildrenChanged();
    // The hook doesn't say what changed, so take the path again (an inserted <mpath> also updates it itself,
    // once it's connected).
    UpdateAnimationPath();
  }

  bool SVGAnimateMotionElement::HasValidAttributeType() const noexcept
  {
    // The targets SVG 1.1 lists: elements that can be transformed.
    // FIXME: <svg> elements, which SVG 2 lets be transformed, aren't moved.
    RefPtr target = ShareRefPtr(TargetElement());
    if (!target || !Is<SVGGraphicsElement>(*target))
    {
      return false;
    }
    switch (target->Interface())
    {
      case svg::ElementInterface::A:
      case svg::ElementInterface::Circle:
      case svg::ElementInterface::ClipPath:
      case svg::ElementInterface::Defs:
      case svg::ElementInterface::Ellipse:
      case svg::ElementInterface::ForeignObject:
      case svg::ElementInterface::G:
      case svg::ElementInterface::Image:
      case svg::ElementInterface::Line:
      case svg::ElementInterface::Mask:
      case svg::ElementInterface::Path:
      case svg::ElementInterface::Polygon:
      case svg::ElementInterface::Polyline:
      case svg::ElementInterface::Rect:
      case svg::ElementInterface::Switch:
      case svg::ElementInterface::Text:
      case svg::ElementInterface::Use:           return true;
      default:                                   return false;
    }
  }

  bool SVGAnimateMotionElement::HasValidAttributeName() const noexcept
  {
    // It animates the target's position, not a named attribute.
    return true;
  }

  void SVGAnimateMotionElement::UpdateAnimationMode() noexcept
  {
    if (_motionPath.IsEmpty())
    {
      SVGAnimationElement::UpdateAnimationMode();
    }
    else
    {
      SetAnimationMode(svg::AnimationMode::Path);
    }
  }

  void SVGAnimateMotionElement::StartAnimation() noexcept
  {
    // The motion is a supplemental transform, after the target's own.
    if (!HasValidAttributeType())
    {
      return;
    }
    if (RefPtr target = ShareRefPtr(TargetElement()))
    {
      if (auto *transform = target->EnsureSupplementalTransform())
      {
        transform->MakeIdentity();
      }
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
    _toPointAtEndOfDuration = null;
    _fromPoint = svg::ParsePoint(fromString).value_or(PointF {});
    _toPoint = svg::ParsePoint(toString).value_or(PointF {});
    return true;
  }

  bool SVGAnimateMotionElement::SetFromAndByValues(DOMStringView fromString, DOMStringView byString) noexcept
  {
    // A by animation is additive.
    _toPointAtEndOfDuration = null;
    if (GetAnimationMode() == svg::AnimationMode::By && !IsAdditive())
    {
      return false;
    }
    _fromPoint = svg::ParsePoint(fromString).value_or(PointF {});
    auto by = svg::ParsePoint(byString).value_or(PointF {});
    _toPoint = PointF(_fromPoint.X() + by.X(), _fromPoint.Y() + by.Y());
    return true;
  }

  bool SVGAnimateMotionElement::SetToAtEndOfDurationValue(DOMStringView toAtEndOfDurationString) noexcept
  {
    _toPointAtEndOfDuration = svg::ParsePoint(toAtEndOfDurationString).value_or(PointF {});
    return true;
  }

  float SVGAnimateMotionElement::RotationFor(float directionAngle) const noexcept
  {
    switch (_rotateMode)
    {
      case RotateMode::Angle:       return _rotateAngle;
      case RotateMode::Auto:        return directionAngle;
      case RotateMode::AutoReverse: return directionAngle + 180;
    }
    return 0;
  }

  void SVGAnimateMotionElement::CalculateAnimatedValue(float percentage, uint32 repeatCount) noexcept
  {
    RefPtr target = ShareRefPtr(TargetElement());
    auto *transform = target ? target->EnsureSupplementalTransform() : nullptr;
    if (!transform)
    {
      return;
    }
    if (!IsAdditive())
    {
      transform->MakeIdentity();
    }

    // Motion between points: along the line from one to the next.
    if (GetAnimationMode() != svg::AnimationMode::Path)
    {
      auto toAtEndOfDuration =
        IsAccumulated() && repeatCount && _toPointAtEndOfDuration ? *_toPointAtEndOfDuration : _toPoint;
      float x = 0;
      float y = 0;
      AnimateAdditiveNumber(percentage, repeatCount, _fromPoint.X(), _toPoint.X(), toAtEndOfDuration.X(), x);
      AnimateAdditiveNumber(percentage, repeatCount, _fromPoint.Y(), _toPoint.Y(), toAtEndOfDuration.Y(), y);
      transform->Translate(x, y);
      auto direction = std::atan2(_toPoint.Y() - _fromPoint.Y(), _toPoint.X() - _fromPoint.X());
      if (auto angle = RotationFor(direction * 180 / std::numbers::pi_v<float>))
      {
        transform->Rotate(angle);
      }
      return;
    }

    // Motion along the path; accumulating adds the path's end point for each repeat before this one.
    krys_debug_assert(!_motionPath.IsEmpty());
    auto length = _motionPath.Length();
    if (IsAccumulated() && repeatCount)
    {
      auto end = _motionPath.MeasureAtLength(length);
      if (end.Found())
      {
        transform->Translate(end.Point().x * repeatCount, end.Point().y * repeatCount);
      }
    }
    auto measure = _motionPath.MeasureAtLength(length * percentage);
    if (!measure.Found())
    {
      return;
    }
    transform->Translate(measure.Point().x, measure.Point().y);
    if (auto angle = RotationFor(measure.Angle()))
    {
      transform->Rotate(angle);
    }
  }

  void SVGAnimateMotionElement::ApplyResultsToTarget() noexcept
  {
    RefPtr target = ShareRefPtr(TargetElement());
    if (!target)
    {
      return;
    }
    auto update = [](SVGElement &element)
    {
      if (auto *renderer = element.Renderer())
      {
        renderer->SetNeedsTransformUpdate();
      }
      element.UpdateSVGRendererForElementChange();
    };
    update(*target);

    // The transform is accumulated on the target already; its instances in <use> trees take a copy.
    auto *targetTransform = target->EnsureSupplementalTransform();
    if (!targetTransform)
    {
      return;
    }
    for (auto &instance : target->Instances())
    {
      auto *transform = instance->EnsureSupplementalTransform();
      if (transform && *transform != *targetTransform)
      {
        *transform = *targetTransform;
        update(*instance);
      }
    }
  }

  Maybe<float> SVGAnimateMotionElement::CalculateDistance(DOMStringView fromString,
                                                          DOMStringView toString) noexcept
  {
    // The distance between two points, for paced motion.
    auto from = svg::ParsePoint(fromString);
    auto to = svg::ParsePoint(toString);
    if (!from || !to)
    {
      return null;
    }
    return (*to - *from).DiagonalLength();
  }
}
