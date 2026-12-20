#include "Krystal.Web/SVG/Animation/AttributeAnimationElement.hpp"
#include "Krystal.Web/SVG/Properties/AttributeAnimator.hpp"

namespace krys::web::svg
{
  AttributeAnimationElement::AttributeAnimationElement(Document &document,
                                                       ElementInterface interface) noexcept
      : SVGAnimationElement(document, interface)
  {
    krys_debug_assert(interface == ElementInterface::Animate || interface == ElementInterface::Set
                      || interface == ElementInterface::AnimateTransform);
  }

  bool AttributeAnimationElement::IsDiscreteAnimator() const noexcept
  {
    if (!HasValidAttributeType())
    {
      return false;
    }
    RefPtr animator = ShareRefPtr(Animator());
    return animator && animator->IsDiscrete();
  }

  bool AttributeAnimationElement::HasValidAttributeType() const noexcept
  {
    return TargetElement() && !HasInvalidCSSAttributeType()
           && TargetElement()->IsAnimatedAttribute(AttributeName());
  }

  AttributeAnimator *AttributeAnimationElement::Animator() const noexcept
  {
    krys_debug_assert(TargetElement() && !HasInvalidCSSAttributeType());
    if (!_animator)
    {
      _animator = TargetElement()->CreateAnimator(AttributeName(), GetAnimationMode(), GetCalcMode(),
                                                  IsAccumulated(), IsAdditive());
    }
    return _animator.get();
  }

  bool AttributeAnimationElement::HasInvalidCSSAttributeType() const noexcept
  {
    if (!TargetElement())
    {
      return false;
    }
    if (!_hasInvalidCSSAttributeType)
    {
      _hasInvalidCSSAttributeType = HasValidAttributeName() && GetAttributeType() == AttributeType::CSS
                                    && !IsTargetAttributeCSSProperty(TargetElement(), AttributeName());
    }
    return *_hasInvalidCSSAttributeType;
  }

  void AttributeAnimationElement::SetTargetElement(SVGElement *targetElement) noexcept
  {
    SVGAnimationElement::SetTargetElement(targetElement);
    ResetAnimation();
  }

  void AttributeAnimationElement::SetAttributeName(const QualifiedName &attributeName) noexcept
  {
    // SVGAnimationElement's override ignores the name; the SMIL element's records it.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call)
    svg::SMILElement::SetAttributeName(attributeName);
    ResetAnimation();
  }

  void AttributeAnimationElement::ResetAnimation() noexcept
  {
    SVGAnimationElement::ResetAnimation();
    _animator = nullptr;
    _hasInvalidCSSAttributeType = null;
  }

  bool AttributeAnimationElement::SetFromAndToValues(DOMStringView fromString,
                                                     DOMStringView toString) noexcept
  {
    RefPtr target = ShareRefPtr(TargetElement());
    RefPtr animator = target ? ShareRefPtr(Animator()) : nullptr;
    if (!animator)
    {
      return false;
    }
    animator->SetFromAndToValues(*target, AnimateRangeString(fromString), AnimateRangeString(toString));
    return true;
  }

  bool AttributeAnimationElement::SetFromAndByValues(DOMStringView fromString,
                                                     DOMStringView byString) noexcept
  {
    // By animation is additive, and neither by nor from-by animates discrete values.
    RefPtr target = ShareRefPtr(TargetElement());
    if (!target)
    {
      return false;
    }
    auto mode = GetAnimationMode();
    if ((mode == AnimationMode::By && !IsAdditive())
        || ((mode == AnimationMode::By || mode == AnimationMode::FromBy) && IsDiscreteAnimator()))
    {
      return false;
    }
    RefPtr animator = ShareRefPtr(Animator());
    if (!animator)
    {
      return false;
    }
    animator->SetFromAndByValues(*target, AnimateRangeString(fromString), AnimateRangeString(byString));
    return true;
  }

  bool AttributeAnimationElement::SetToAtEndOfDurationValue(DOMStringView toAtEndOfDurationString) noexcept
  {
    // Discrete values don't accumulate.
    RefPtr target = ShareRefPtr(TargetElement());
    if (!target || toAtEndOfDurationString.empty())
    {
      return false;
    }
    if (IsDiscreteAnimator())
    {
      return true;
    }
    RefPtr animator = ShareRefPtr(Animator());
    if (!animator)
    {
      return false;
    }
    animator->SetToAtEndOfDurationValue(*target, AnimateRangeString(toAtEndOfDurationString));
    return true;
  }

  void AttributeAnimationElement::StartAnimation() noexcept
  {
    RefPtr target = ShareRefPtr(TargetElement());
    if (RefPtr animator = target ? ShareRefPtr(Animator()) : nullptr)
    {
      animator->Start(*target);
    }
  }

  void AttributeAnimationElement::CalculateAnimatedValue(float progress, uint32 repeatCount) noexcept
  {
    RefPtr target = ShareRefPtr(TargetElement());
    if (!target)
    {
      return;
    }
    // <set> sets its value at once; discrete animation switches halfway.
    krys_debug_assert(progress >= 0 && progress <= 1);
    if (Interface() == ElementInterface::Set)
    {
      progress = 1;
    }
    if (GetCalcMode() == CalcMode::Discrete)
    {
      progress = progress < 0.5f ? 0.0f : 1.0f;
    }
    if (RefPtr animator = ShareRefPtr(Animator()))
    {
      animator->Animate(*target, progress, repeatCount);
    }
  }

  void AttributeAnimationElement::ApplyResultsToTarget() noexcept
  {
    RefPtr target = ShareRefPtr(TargetElement());
    if (RefPtr animator = target ? ShareRefPtr(Animator()) : nullptr)
    {
      animator->Apply(*target);
    }
  }

  void AttributeAnimationElement::StopAnimation(SVGElement *targetElement) noexcept
  {
    RefPtr target = ShareRefPtr(targetElement);
    RefPtr animator = ShareRefPtr(AnimatorIfExists());
    if (target && animator)
    {
      animator->Stop(*target);
    }
  }

  bool AttributeAnimationElement::AnimatesDiscreteValues() const noexcept
  {
    // Only <animate> switches to discrete values; <set> has none, and transform lists interpolate.
    return Interface() == ElementInterface::Animate && IsDiscreteAnimator();
  }

  Maybe<float> AttributeAnimationElement::CalculateDistance(DOMStringView fromString,
                                                            DOMStringView toString) noexcept
  {
    // FIXME: A float isn't enough for paced animation of lists.
    RefPtr target = ShareRefPtr(TargetElement());
    RefPtr animator = target ? ShareRefPtr(Animator()) : nullptr;
    if (!animator)
    {
      return null;
    }
    return animator->CalculateDistance(*target, AnimateRangeString(fromString), AnimateRangeString(toString));
  }
}
