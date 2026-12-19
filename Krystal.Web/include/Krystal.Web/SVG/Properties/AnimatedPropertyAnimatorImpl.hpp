/*
 * Copyright (C) 2018-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/SVG/Properties/AnimatedPropertyAnimator.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/Properties/AnimationAdditiveListFunctionImpl.hpp"
#include "Krystal.Web/SVG/Properties/AnimationAdditiveValueFunctionImpl.hpp"
#include "Krystal.Web/SVG/Properties/AnimationDiscreteFunctionImpl.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web::svg
{
  class AnimatedAngleAnimator;
  class AnimatedIntegerPairAnimator;
  class AnimatedOrientTypeAnimator;
  template <typename TAnimatedPropertyAnimator1, typename TAnimatedPropertyAnimator2>
  class AnimatedPropertyPairAnimator;

  class AnimatedAngleAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedAngle, AnimationAngleFunction>
  {
    friend class AnimatedPropertyPairAnimator<AnimatedAngleAnimator, AnimatedOrientTypeAnimator>;
    friend class AnimatedAngleOrientAnimator;
    using Base = AnimatedPropertyAnimator<SVGAnimatedAngle, AnimationAngleFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedAngleAnimator> Create(const QualifiedName &attributeName,
                                                            Ref<SVGAnimatedAngle> &animated,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedAngleAnimator(attributeName, animated, animationMode, calcMode,
                                                 isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal()->Value());
    }
  };

  class AnimatedBooleanAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedBoolean, AnimationBooleanFunction>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedBoolean, AnimationBooleanFunction>;

  public:
    using Base::Base;

    KRYS_NODISCARD static Ref<AnimatedBooleanAnimator> Create(const QualifiedName &attributeName,
                                                              Ref<SVGAnimatedBoolean> &animated,
                                                              AnimationMode animationMode, CalcMode calcMode,
                                                              bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedBooleanAnimator(attributeName, animated, animationMode, calcMode,
                                                   isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      bool &animated = _animated->AnimVal();
      _function.Animate(targetElement, progress, repeatCount, animated);
    }
  };

  template <typename TEnum>
  class AnimatedEnumerationAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedEnumeration, AnimationEnumerationFunction<TEnum>>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedEnumeration, AnimationEnumerationFunction<TEnum>>;
    using Base::_animated;
    using Base::_function;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedEnumerationAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedEnumeration> &animated,
             AnimationMode animationMode, CalcMode calcMode, bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedEnumerationAnimator<TEnum>(attributeName, animated, animationMode,
                                                              calcMode, isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      TEnum animated {};
      _function.Animate(targetElement, progress, repeatCount, animated);
      _animated->template SetAnimVal<TEnum>(animated);
    }
  };

  class AnimatedIntegerAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedInteger, AnimationIntegerFunction>
  {
    friend class AnimatedPropertyPairAnimator<AnimatedIntegerAnimator, AnimatedIntegerAnimator>;
    friend class AnimatedIntegerPairAnimator;
    using Base = AnimatedPropertyAnimator<SVGAnimatedInteger, AnimationIntegerFunction>;

  public:
    using Base::Base;

    KRYS_NODISCARD static Ref<AnimatedIntegerAnimator> Create(const QualifiedName &attributeName,
                                                              Ref<SVGAnimatedInteger> &animated,
                                                              AnimationMode animationMode, CalcMode calcMode,
                                                              bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedIntegerAnimator(attributeName, animated, animationMode, calcMode,
                                                   isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal());
    }
  };

  class AnimatedLengthAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedLength, AnimationLengthFunction>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedLength, AnimationLengthFunction>;

  public:
    AnimatedLengthAnimator(const QualifiedName &attributeName, Ref<SVGAnimatedLength> &animated,
                           AnimationMode animationMode, CalcMode calcMode, bool isAccumulated,
                           bool isAdditive, LengthDirection lengthMode) noexcept
        : Base(attributeName, animated, animationMode, calcMode, isAccumulated, isAdditive, lengthMode)
    {
    }

    KRYS_NODISCARD static Ref<AnimatedLengthAnimator> Create(const QualifiedName &attributeName,
                                                             Ref<SVGAnimatedLength> &animated,
                                                             AnimationMode animationMode, CalcMode calcMode,
                                                             bool isAccumulated, bool isAdditive,
                                                             LengthDirection lengthMode) noexcept
    {
      return AdoptRef(*new AnimatedLengthAnimator(attributeName, animated, animationMode, calcMode,
                                                  isAccumulated, isAdditive, lengthMode));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal()->Value());
    }
  };

  class AnimatedLengthListAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedLengthList, AnimationLengthListFunction>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedLengthList, AnimationLengthListFunction>;

  public:
    AnimatedLengthListAnimator(const QualifiedName &attributeName, Ref<SVGAnimatedLengthList> &animated,
                               AnimationMode animationMode, CalcMode calcMode, bool isAccumulated,
                               bool isAdditive, LengthDirection lengthMode) noexcept
        : Base(attributeName, animated, animationMode, calcMode, isAccumulated, isAdditive, lengthMode)
    {
    }

    KRYS_NODISCARD static Ref<AnimatedLengthListAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedLengthList> &animated,
             AnimationMode animationMode, CalcMode calcMode, bool isAccumulated, bool isAdditive,
             LengthDirection lengthMode) noexcept
    {
      return AdoptRef(*new AnimatedLengthListAnimator(attributeName, animated, animationMode, calcMode,
                                                      isAccumulated, isAdditive, lengthMode));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal());
    }
  };

  class AnimatedNumberAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedNumber, AnimationNumberFunction>
  {
    friend class AnimatedPropertyPairAnimator<AnimatedNumberAnimator, AnimatedNumberAnimator>;
    friend class AnimatedNumberPairAnimator;
    using Base = AnimatedPropertyAnimator<SVGAnimatedNumber, AnimationNumberFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedNumberAnimator> Create(const QualifiedName &attributeName,
                                                             Ref<SVGAnimatedNumber> &animated,
                                                             AnimationMode animationMode, CalcMode calcMode,
                                                             bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedNumberAnimator(attributeName, animated, animationMode, calcMode,
                                                  isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal());
    }
  };

  class AnimatedNumberListAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedNumberList, AnimationNumberListFunction>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedNumberList, AnimationNumberListFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedNumberListAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedNumberList> &animated,
             AnimationMode animationMode, CalcMode calcMode, bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedNumberListAnimator(attributeName, animated, animationMode, calcMode,
                                                      isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal());
    }
  };

  class AnimatedPointListAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedPointList, AnimationPointListFunction>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedPointList, AnimationPointListFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedPointListAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedPointList> &animated,
             AnimationMode animationMode, CalcMode calcMode, bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedPointListAnimator(attributeName, animated, animationMode, calcMode,
                                                     isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal());
    }
  };

  class AnimatedOrientTypeAnimator final
      : public AnimatedPropertyAnimator<AnimatedOrientType, AnimationOrientTypeFunction>
  {
    friend class AnimatedPropertyPairAnimator<AnimatedAngleAnimator, AnimatedOrientTypeAnimator>;
    friend class AnimatedAngleOrientAnimator;
    using Base = AnimatedPropertyAnimator<AnimatedOrientType, AnimationOrientTypeFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedOrientTypeAnimator>
      Create(const QualifiedName &attributeName, Ref<AnimatedOrientType> &animated,
             AnimationMode animationMode, CalcMode calcMode, bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedOrientTypeAnimator(attributeName, animated, animationMode, calcMode,
                                                      isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      SVGMarkerOrientType animated {};
      _function.Animate(targetElement, progress, repeatCount, animated);
      _animated->SetAnimVal(animated);
    }
  };

  class AnimatedPreserveAspectRatioAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedPreserveAspectRatio, AnimationPreserveAspectRatioFunction>
  {
    using Base =
      AnimatedPropertyAnimator<SVGAnimatedPreserveAspectRatio, AnimationPreserveAspectRatioFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedPreserveAspectRatioAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedPreserveAspectRatio> &animated,
             AnimationMode animationMode, CalcMode calcMode, bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedPreserveAspectRatioAnimator(attributeName, animated, animationMode,
                                                               calcMode, isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      PreserveAspectRatio &animated = _animated->AnimVal()->Value();
      _function.Animate(targetElement, progress, repeatCount, animated);
    }
  };

  class AnimatedRectAnimator final : public AnimatedPropertyAnimator<SVGAnimatedRect, AnimationRectFunction>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedRect, AnimationRectFunction>;

  public:
    using Base::Base;

    KRYS_NODISCARD static Ref<AnimatedRectAnimator> Create(const QualifiedName &attributeName,
                                                           Ref<SVGAnimatedRect> &animated,
                                                           AnimationMode animationMode, CalcMode calcMode,
                                                           bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedRectAnimator(attributeName, animated, animationMode, calcMode,
                                                isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal()->Value());
    }
  };

  class AnimatedStringAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedString, AnimationStringFunction>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedString, AnimationStringFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedStringAnimator> Create(const QualifiedName &attributeName,
                                                             Ref<SVGAnimatedString> &animated,
                                                             AnimationMode animationMode, CalcMode calcMode,
                                                             bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedStringAnimator(attributeName, animated, animationMode, calcMode,
                                                  isAccumulated, isAdditive));
    }

  private:
    KRYS_NODISCARD bool IsAnimatedStyleClassAnimator() const noexcept
    {
      return _attributeName.Matches(SVGNames::ClassAttr());
    }

    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      DOMString &animated = _animated->AnimVal();
      _function.Animate(targetElement, progress, repeatCount, animated);
    }

    void Apply(SVGElement &targetElement) noexcept final
    {
      Base::Apply(targetElement);
      if (IsAnimatedStyleClassAnimator())
      {
        InvalidateStyle(targetElement);
      }
    }

    void Stop(SVGElement &targetElement) noexcept final
    {
      if (!_animated->IsAnimating())
      {
        return;
      }

      Base::Stop(targetElement);
      if (IsAnimatedStyleClassAnimator())
      {
        InvalidateStyle(targetElement);
      }
    }
  };

  class AnimatedTransformListAnimator final
      : public AnimatedPropertyAnimator<SVGAnimatedTransformList, AnimationTransformListFunction>
  {
    using Base = AnimatedPropertyAnimator<SVGAnimatedTransformList, AnimationTransformListFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedTransformListAnimator>
      Create(const QualifiedName &attributeName, Ref<SVGAnimatedTransformList> &animated,
             AnimationMode animationMode, CalcMode calcMode, bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedTransformListAnimator(attributeName, animated, animationMode, calcMode,
                                                         isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal());
    }
  };
}

namespace krys::web::svg
{
  class AnimatedPathDataAnimator final
      : public AnimatedPropertyAnimator<AnimatedPathData, PathDataAnimationFunction>
  {
    using Base = AnimatedPropertyAnimator<AnimatedPathData, PathDataAnimationFunction>;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<AnimatedPathDataAnimator> Create(const QualifiedName &attributeName,
                                                               Ref<AnimatedPathData> &animated,
                                                               AnimationMode animationMode, CalcMode calcMode,
                                                               bool isAccumulated, bool isAdditive) noexcept
    {
      return AdoptRef(*new AnimatedPathDataAnimator(attributeName, animated, animationMode, calcMode,
                                                    isAccumulated, isAdditive));
    }

  private:
    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount) noexcept final
    {
      _function.Animate(targetElement, progress, repeatCount, _animated->AnimVal()->Value());
    }
  };
}
