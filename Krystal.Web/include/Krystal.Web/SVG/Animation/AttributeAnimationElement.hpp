#pragma once

#include "Krystal.Web/SVG/Elements/SVGAnimationElement.hpp"

namespace krys::web::svg
{
  class AttributeAnimator;

  /// @brief The base of the animation elements that animate an attribute or property of their target through
  /// an animator: `<animate>`, `<set>` and `<animateTransform>`.
  /// @note Not a spec interface.
  class AttributeAnimationElement : public SVGAnimationElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(AttributeAnimationElement);

  private:
    // Made for the target and attribute when first needed, and dropped when either changes.
    mutable RefPtr<AttributeAnimator> _animator;
    mutable Maybe<bool> _hasInvalidCSSAttributeType;

  public:
    /// @brief Whether the target attribute's values can't be interpolated, only switched between.
    KRYS_NODISCARD bool IsDiscreteAnimator() const noexcept;

  protected:
    AttributeAnimationElement(Document &document, ElementInterface interface) noexcept;

    KRYS_NODISCARD bool HasValidAttributeType() const noexcept override;

    /// @brief A value of `values`, `from`, `to` or `by` as the target attribute's syntax.
    KRYS_NODISCARD virtual DOMString AnimateRangeString(DOMStringView string) const noexcept
    {
      return DOMString {string};
    }

  private:
    KRYS_NODISCARD AttributeAnimator *Animator() const noexcept;

    KRYS_NODISCARD AttributeAnimator *AnimatorIfExists() const noexcept
    {
      return _animator.get();
    }

    // Whether attributeType is CSS but the attribute isn't an animated CSS property.
    KRYS_NODISCARD bool HasInvalidCSSAttributeType() const noexcept;

    void SetTargetElement(SVGElement *targetElement) noexcept override;

    void SetAttributeName(const QualifiedName &attributeName) noexcept override;

    void ResetAnimation() noexcept override;

    bool SetFromAndToValues(DOMStringView fromString, DOMStringView toString) noexcept override;

    bool SetFromAndByValues(DOMStringView fromString, DOMStringView byString) noexcept override;

    bool SetToAtEndOfDurationValue(DOMStringView toAtEndOfDurationString) noexcept override;

    void StartAnimation() noexcept override;

    void CalculateAnimatedValue(float progress, uint32 repeatCount) noexcept override;

    void ApplyResultsToTarget() noexcept override;

    void StopAnimation(SVGElement *targetElement) noexcept override;

    KRYS_NODISCARD bool AnimatesDiscreteValues() const noexcept override;

    KRYS_NODISCARD Maybe<float> CalculateDistance(DOMStringView fromString,
                                                  DOMStringView toString) noexcept override;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::svg::AttributeAnimationElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    using enum krys::web::svg::ElementInterface;
    auto interface = element.Interface();
    return interface == Animate || interface == AnimateTransform || interface == Set;
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
