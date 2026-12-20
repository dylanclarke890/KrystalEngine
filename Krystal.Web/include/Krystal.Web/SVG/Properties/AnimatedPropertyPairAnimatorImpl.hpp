/*
 * Copyright (C) 2018-2021 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/SVG/Properties/AnimatedPropertyAnimatorImpl.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyPairAnimator.hpp"

namespace krys::web
{
  class SVGElement;
}

namespace krys::web::svg
{
  class AnimatedAngleOrientAnimator final
      : public AnimatedPropertyPairAnimator<AnimatedAngleAnimator, AnimatedOrientTypeAnimator>
  {
    using Base = AnimatedPropertyPairAnimator<AnimatedAngleAnimator, AnimatedOrientTypeAnimator>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedAngleOrientAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedAngle> &animated1,
             Ref<AnimatedOrientType> &animated2, AnimationMode animationMode, CalcMode calcMode,
             bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedAngleOrientAnimator(attributeName, animated1, animated2, animationMode,
                                                       calcMode, isAccumulated, isAdditive));
    }

  private:
    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept final
    {
      auto pairFrom = PropertyTraits<std::pair<Angle, svg::MarkerOrient>>::FromString(targetElement, from);
      auto pairTo = PropertyTraits<std::pair<Angle, svg::MarkerOrient>>::FromString(targetElement, to);

      _animatedPropertyAnimator1->_function._from = pairFrom.first;
      _animatedPropertyAnimator1->_function._to = pairTo.first;

      _animatedPropertyAnimator2->_function._from = pairFrom.second;
      _animatedPropertyAnimator2->_function._to = pairTo.second;
    }

    void SetFromAndByValues(SVGElement &targetElement, DOMStringView from, DOMStringView by) noexcept final
    {
      SetFromAndToValues(targetElement, from, by);
      if (_animatedPropertyAnimator2->_function._from != svg::MarkerOrient::Angle
          || _animatedPropertyAnimator2->_function._to != svg::MarkerOrient::Angle)
      {
        return;
      }
      _animatedPropertyAnimator1->_function.AddFromAndToValues(targetElement);
    }

    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      if (_animatedPropertyAnimator2->_function._from != _animatedPropertyAnimator2->_function._to)
      {
        // Discrete animation - no linear interpolation possible between values (e.g. auto to angle).
        _animatedPropertyAnimator2->Animate(targetElement, progress, repeatCount);

        Angle animatedAngle;
        if (progress < 0.5f && _animatedPropertyAnimator2->_function._from == svg::MarkerOrient::Angle)
        {
          animatedAngle = _animatedPropertyAnimator1->_function._from;
        }
        else if (progress >= 0.5f && _animatedPropertyAnimator2->_function._to == svg::MarkerOrient::Angle)
        {
          animatedAngle = _animatedPropertyAnimator1->_function._to;
        }

        _animatedPropertyAnimator1->_animated->SetAnimVal(animatedAngle);
        return;
      }

      if (_animatedPropertyAnimator2->_function._from == svg::MarkerOrient::Angle)
      {
        // Regular from- toangle animation, with support for smooth interpolation, and additive and
        // accumulated animation.
        _animatedPropertyAnimator2->_animated->SetAnimVal(svg::MarkerOrient::Angle);

        _animatedPropertyAnimator1->Animate(targetElement, progress, repeatCount);
        return;
      }

      // auto, auto-start-reverse, or unknown.
      _animatedPropertyAnimator1->_animated->AnimVal()->Value() = Angle {};

      if (_animatedPropertyAnimator2->_function._from == svg::MarkerOrient::Auto
          || _animatedPropertyAnimator2->_function._from == svg::MarkerOrient::AutoStartReverse)
      {
        _animatedPropertyAnimator2->_animated->SetAnimVal(_animatedPropertyAnimator2->_function._from);
      }
      else
      {
        _animatedPropertyAnimator2->_animated->SetAnimVal(svg::MarkerOrient::Unknown);
      }
    }

    void Stop(SVGElement &targetElement) noexcept final
    {
      if (!_animatedPropertyAnimator1->_animated->IsAnimating())
      {
        return;
      }
      Apply(targetElement);
      Base::Stop(targetElement);
    }
  };

  class AnimatedIntegerPairAnimator final
      : public AnimatedPropertyPairAnimator<AnimatedIntegerAnimator, AnimatedIntegerAnimator>
  {
    using Base = AnimatedPropertyPairAnimator<AnimatedIntegerAnimator, AnimatedIntegerAnimator>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedIntegerPairAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedInteger> &animated1,
             Ref<SVGAnimatedInteger> &animated2, AnimationMode animationMode, CalcMode calcMode,
             bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedIntegerPairAnimator(attributeName, animated1, animated2, animationMode,
                                                       calcMode, isAccumulated, isAdditive));
    }

  private:
    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept final
    {
      auto pairFrom = PropertyTraits<std::pair<int32, int32>>::FromString(targetElement, from);
      auto pairTo = PropertyTraits<std::pair<int32, int32>>::FromString(targetElement, to);

      _animatedPropertyAnimator1->_function._from = pairFrom.first;
      _animatedPropertyAnimator1->_function._to = pairTo.first;

      _animatedPropertyAnimator2->_function._from = pairFrom.second;
      _animatedPropertyAnimator2->_function._to = pairTo.second;
    }

    void SetFromAndByValues(SVGElement &targetElement, DOMStringView from, DOMStringView by) noexcept final
    {
      auto pairFrom = PropertyTraits<std::pair<int32, int32>>::FromString(targetElement, from);
      auto pairBy = PropertyTraits<std::pair<int32, int32>>::FromString(targetElement, by);

      _animatedPropertyAnimator1->_function._from = pairFrom.first;
      _animatedPropertyAnimator1->_function._to = pairFrom.first + pairBy.first;

      _animatedPropertyAnimator2->_function._from = pairFrom.second;
      _animatedPropertyAnimator2->_function._to = pairFrom.second + pairBy.second;
    }

    void SetToAtEndOfDurationValue(SVGElement &targetElement, DOMStringView toAtEndOfDuration) noexcept final
    {
      auto pairToAtEndOfDuration =
        PropertyTraits<std::pair<int32, int32>>::FromString(targetElement, toAtEndOfDuration);
      _animatedPropertyAnimator1->_function._toAtEndOfDuration = pairToAtEndOfDuration.first;
      _animatedPropertyAnimator2->_function._toAtEndOfDuration = pairToAtEndOfDuration.second;
    }
  };

  class AnimatedNumberPairAnimator final
      : public AnimatedPropertyPairAnimator<AnimatedNumberAnimator, AnimatedNumberAnimator>
  {
    using Base = AnimatedPropertyPairAnimator<AnimatedNumberAnimator, AnimatedNumberAnimator>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedNumberPairAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedNumber> &animated1,
             Ref<SVGAnimatedNumber> &animated2, AnimationMode animationMode, CalcMode calcMode,
             bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedNumberPairAnimator(attributeName, animated1, animated2, animationMode,
                                                      calcMode, isAccumulated, isAdditive));
    }

  private:
    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept final
    {
      auto pairFrom = PropertyTraits<std::pair<float, float>>::FromString(targetElement, from);
      auto pairTo = PropertyTraits<std::pair<float, float>>::FromString(targetElement, to);

      _animatedPropertyAnimator1->_function._from = pairFrom.first;
      _animatedPropertyAnimator1->_function._to = pairTo.first;

      _animatedPropertyAnimator2->_function._from = pairFrom.second;
      _animatedPropertyAnimator2->_function._to = pairTo.second;
    }

    void SetFromAndByValues(SVGElement &targetElement, DOMStringView from, DOMStringView by) noexcept final
    {
      auto pairFrom = PropertyTraits<std::pair<float, float>>::FromString(targetElement, from);
      auto pairBy = PropertyTraits<std::pair<float, float>>::FromString(targetElement, by);

      _animatedPropertyAnimator1->_function._from = pairFrom.first;
      _animatedPropertyAnimator1->_function._to = pairFrom.first + pairBy.first;

      _animatedPropertyAnimator2->_function._from = pairFrom.second;
      _animatedPropertyAnimator2->_function._to = pairFrom.second + pairBy.second;
    }

    void SetToAtEndOfDurationValue(SVGElement &targetElement, DOMStringView toAtEndOfDuration) noexcept final
    {
      auto pairToAtEndOfDuration =
        PropertyTraits<std::pair<float, float>>::FromString(targetElement, toAtEndOfDuration);
      _animatedPropertyAnimator1->_function._toAtEndOfDuration = pairToAtEndOfDuration.first;
      _animatedPropertyAnimator2->_function._toAtEndOfDuration = pairToAtEndOfDuration.second;
    }
  };
}
