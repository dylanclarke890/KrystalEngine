#pragma once

#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/SVG/Elements/SVGAnimationElement.hpp"

namespace krys
{
  class AffineTransform;
}

namespace krys::web
{
  /// @brief The `<animateMotion>` element: moves its target along a motion path, given by an `<mpath>` child,
  /// the `path` attribute, or the points of `values` or `from`, `to` and `by`.
  /// @see https://svgwg.org/specs/animations/#AnimateMotionElement
  class SVGAnimateMotionElement final : public SVGAnimationElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGAnimateMotionElement);

    // What `rotate` turns the target by: an angle, or the motion's direction (turned round for auto-reverse).
    enum class RotateMode : uint8
    {
      Angle,
      Auto,
      AutoReverse,
    };

  private:
    // FIXME: Percentages in from, to, by and values aren't supported.
    PointF _fromPoint;
    PointF _toPoint;
    Maybe<PointF> _toPointAtEndOfDuration;

    // The `path` attribute's path, and the motion path in use (an <mpath>'s or the attribute's).
    Path _pathAttribute;
    Path _motionPath;

    RotateMode _rotateMode {RotateMode::Angle};
    float _rotateAngle {0};

  public:
    explicit SVGAnimateMotionElement(Document &document) noexcept;

    /// @brief Takes the motion path again, from the first `<mpath>` that references a `<path>` or shape, or
    /// else the `path` attribute.
    void UpdateAnimationPath() noexcept;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void OnChildrenChanged() noexcept final;

    KRYS_NODISCARD bool HasValidAttributeType() const noexcept final;

    KRYS_NODISCARD bool HasValidAttributeName() const noexcept final;

    void UpdateAnimationMode() noexcept final;

    void StartAnimation() noexcept final;

    void StopAnimation(SVGElement *targetElement) noexcept final;

    bool SetFromAndToValues(DOMStringView fromString, DOMStringView toString) noexcept final;

    bool SetFromAndByValues(DOMStringView fromString, DOMStringView byString) noexcept final;

    bool SetToAtEndOfDurationValue(DOMStringView toAtEndOfDurationString) noexcept final;

    void CalculateAnimatedValue(float percentage, uint32 repeatCount) noexcept final;

    void ApplyResultsToTarget() noexcept final;

    KRYS_NODISCARD Maybe<float> CalculateDistance(DOMStringView fromString,
                                                  DOMStringView toString) noexcept final;

    // The rotation `rotate` gives for motion in the direction @p directionAngle, in degrees.
    KRYS_NODISCARD float RotationFor(float directionAngle) const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGAnimateMotionElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.Interface() == krys::web::svg::ElementInterface::AnimateMotion;
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
