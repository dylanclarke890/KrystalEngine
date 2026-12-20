/*
 * Copyright (C) 2018-2019 Apple Inc. All rights reserved.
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

#include "Krystal.Web/SVG/MarkerTypes.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyAccessorImpl.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyPairAccessor.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyPairAnimatorImpl.hpp"

namespace krys::web::svg
{
  /// @brief Reaches a marker's `orient`, reflected by an angle and an orient type.
  template <typename TOwner>
  class AnimatedAngleOrientAccessor final
      : public AnimatedPropertyPairAccessor<TOwner, AnimatedAngleAccessor<TOwner>,
                                            AnimatedOrientTypeAccessor<TOwner>>
  {
    using Base =
      AnimatedPropertyPairAccessor<TOwner, AnimatedAngleAccessor<TOwner>, AnimatedOrientTypeAccessor<TOwner>>;
    using Base::_accessor1;
    using Base::_accessor2;
    using Base::Property1;
    using Base::Property2;

  public:
    using Base::Base;

    template <Ref<SVGAnimatedAngle> TOwner::*property1, Ref<AnimatedOrientType> TOwner::*property2>
    KRYS_NODISCARD static const MemberAccessor<TOwner> &Singleton() noexcept
    {
      return Base::template Singleton<AnimatedAngleOrientAccessor, property1, property2>();
    }

  private:
    void SetDirty(const TOwner &owner, AnimatedProperty &animatedProperty) const noexcept final
    {
      auto type = static_cast<svg::MarkerOrient>(Property2(owner)->BaseVal());
      if (_accessor1.Matches(owner, animatedProperty) && type != svg::MarkerOrient::Angle)
      {
        Property2(owner)->SetBaseValInternal(svg::MarkerOrient::Angle);
      }
      else if (_accessor2.Matches(owner, animatedProperty) && type != svg::MarkerOrient::Angle)
      {
        Property1(owner)->SetBaseValInternal({});
      }
      animatedProperty.SetDirty();
    }

    KRYS_NODISCARD Maybe<DOMString> Synchronize(const TOwner &owner) const noexcept final
    {
      bool dirty1 = Property1(owner)->IsDirty();
      bool dirty2 = Property2(owner)->IsDirty();
      if (!(dirty1 || dirty2))
      {
        return {};
      }

      auto type = static_cast<svg::MarkerOrient>(Property2(owner)->BaseVal());

      DOMString string1 = dirty1 ? *Property1(owner)->Synchronize() : Property1(owner)->BaseValAsString();
      DOMString string2 = dirty2 ? *Property2(owner)->Synchronize() : Property2(owner)->BaseValAsString();
      return type == svg::MarkerOrient::Auto || type == svg::MarkerOrient::AutoStartReverse ? string2
                                                                                            : string1;
    }

    KRYS_NODISCARD RefPtr<AttributeAnimator> CreateAnimator(TOwner &owner, const QualifiedName &attributeName,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated,
                                                            bool isAdditive) const noexcept final
    {
      return AnimatedAngleOrientAnimator::Create(attributeName, Property1(owner), Property2(owner),
                                                 animationMode, calcMode, isAccumulated, isAdditive);
    }

    void AppendAnimatedInstance(TOwner &owner, AttributeAnimator &animator) const noexcept final
    {
      static_cast<AnimatedAngleOrientAnimator &>(animator).AppendAnimatedInstance(Property1(owner),
                                                                                  Property2(owner));
    }
  };

  /// @brief Reaches a pair of animated integers reflecting one attribute (`order`).
  template <typename TOwner>
  class AnimatedIntegerPairAccessor final
      : public AnimatedPropertyPairAccessor<TOwner, AnimatedIntegerAccessor<TOwner>,
                                            AnimatedIntegerAccessor<TOwner>>
  {
    using Base =
      AnimatedPropertyPairAccessor<TOwner, AnimatedIntegerAccessor<TOwner>, AnimatedIntegerAccessor<TOwner>>;
    using Base::Property1;
    using Base::Property2;

  public:
    using Base::Base;

    template <Ref<SVGAnimatedInteger> TOwner::*property1, Ref<SVGAnimatedInteger> TOwner::*property2>
    KRYS_NODISCARD static const MemberAccessor<TOwner> &Singleton() noexcept
    {
      return Base::template Singleton<AnimatedIntegerPairAccessor, property1, property2>();
    }

  private:
    KRYS_NODISCARD Maybe<DOMString> Synchronize(const TOwner &owner) const noexcept final
    {
      bool dirty1 = Property1(owner)->IsDirty();
      bool dirty2 = Property2(owner)->IsDirty();
      if (!(dirty1 || dirty2))
      {
        return {};
      }

      DOMString string1 = dirty1 ? *Property1(owner)->Synchronize() : Property1(owner)->BaseValAsString();
      DOMString string2 = dirty2 ? *Property2(owner)->Synchronize() : Property2(owner)->BaseValAsString();
      return string1 == string2 ? string1 : string1 + u8", " + string2;
    }

    KRYS_NODISCARD RefPtr<AttributeAnimator> CreateAnimator(TOwner &owner, const QualifiedName &attributeName,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated,
                                                            bool isAdditive) const noexcept final
    {
      return AnimatedIntegerPairAnimator::Create(attributeName, Property1(owner), Property2(owner),
                                                 animationMode, calcMode, isAccumulated, isAdditive);
    }

    void AppendAnimatedInstance(TOwner &owner, AttributeAnimator &animator) const noexcept final
    {
      static_cast<AnimatedIntegerPairAnimator &>(animator).AppendAnimatedInstance(Property1(owner),
                                                                                  Property2(owner));
    }
  };

  /// @brief Reaches a pair of animated numbers reflecting one attribute (`stdDeviation`, `radius`, ...).
  template <typename TOwner>
  class AnimatedNumberPairAccessor final
      : public AnimatedPropertyPairAccessor<TOwner, AnimatedNumberAccessor<TOwner>,
                                            AnimatedNumberAccessor<TOwner>>
  {
    using Base =
      AnimatedPropertyPairAccessor<TOwner, AnimatedNumberAccessor<TOwner>, AnimatedNumberAccessor<TOwner>>;
    using Base::Property1;
    using Base::Property2;

  public:
    using Base::Base;

    template <Ref<SVGAnimatedNumber> TOwner::*property1, Ref<SVGAnimatedNumber> TOwner::*property2>
    KRYS_NODISCARD static const MemberAccessor<TOwner> &Singleton() noexcept
    {
      return Base::template Singleton<AnimatedNumberPairAccessor, property1, property2>();
    }

  private:
    KRYS_NODISCARD Maybe<DOMString> Synchronize(const TOwner &owner) const noexcept final
    {
      bool dirty1 = Property1(owner)->IsDirty();
      bool dirty2 = Property2(owner)->IsDirty();
      if (!(dirty1 || dirty2))
      {
        return {};
      }

      DOMString string1 = dirty1 ? *Property1(owner)->Synchronize() : Property1(owner)->BaseValAsString();
      DOMString string2 = dirty2 ? *Property2(owner)->Synchronize() : Property2(owner)->BaseValAsString();
      return string1 == string2 ? string1 : string1 + u8", " + string2;
    }

    KRYS_NODISCARD RefPtr<AttributeAnimator> CreateAnimator(TOwner &owner, const QualifiedName &attributeName,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated,
                                                            bool isAdditive) const noexcept final
    {
      return AnimatedNumberPairAnimator::Create(attributeName, Property1(owner), Property2(owner),
                                                animationMode, calcMode, isAccumulated, isAdditive);
    }

    void AppendAnimatedInstance(TOwner &owner, AttributeAnimator &animator) const noexcept final
    {
      static_cast<AnimatedNumberPairAnimator &>(animator).AppendAnimatedInstance(Property1(owner),
                                                                                 Property2(owner));
    }
  };
}
