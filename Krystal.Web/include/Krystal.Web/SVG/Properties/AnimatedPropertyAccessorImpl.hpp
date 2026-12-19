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

#include "Krystal.Web/SVG/Properties/AnimatedPropertyAccessor.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyAnimatorImpl.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"

#define KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AccessorName, AnimatedPropertyType, AnimatorType)                \
  template <typename TOwner>                                                                                 \
  class AccessorName final : public svg::AnimatedPropertyAccessor<TOwner, AnimatedPropertyType>              \
  {                                                                                                          \
    using Base = svg::AnimatedPropertyAccessor<TOwner, AnimatedPropertyType>;                                \
                                                                                                             \
  public:                                                                                                    \
    using Base::Base;                                                                                        \
                                                                                                             \
    template <Ref<AnimatedPropertyType> TOwner::*property>                                                   \
    KRYS_NODISCARD static const svg::MemberAccessor<TOwner> &Singleton() noexcept                            \
    {                                                                                                        \
      return Base::template Singleton<AccessorName, property>();                                             \
    }                                                                                                        \
                                                                                                             \
  private:                                                                                                   \
    KRYS_NODISCARD RefPtr<svg::AttributeAnimator>                                                            \
      CreateAnimator(TOwner &owner, const krys::web::QualifiedName &attributeName,                           \
                     krys::web::svg::AnimationMode animationMode, krys::web::svg::CalcMode calcMode,         \
                     bool isAccumulated, bool isAdditive) const noexcept final                               \
    {                                                                                                        \
      return AnimatorType::Create(attributeName, Base::Property(owner), animationMode, calcMode,             \
                                  isAccumulated, isAdditive);                                                \
    }                                                                                                        \
                                                                                                             \
    void AppendAnimatedInstance(TOwner &owner, svg::AttributeAnimator &animator) const noexcept final        \
    {                                                                                                        \
      static_cast<AnimatorType &>(animator).AppendAnimatedInstance(Base::Property(owner));                   \
    }                                                                                                        \
  };

namespace krys::web::svg
{
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedAngleAccessor, SVGAnimatedAngle, AnimatedAngleAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedBooleanAccessor, SVGAnimatedBoolean, AnimatedBooleanAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedIntegerAccessor, SVGAnimatedInteger, AnimatedIntegerAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedNumberAccessor, SVGAnimatedNumber, AnimatedNumberAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedNumberListAccessor, SVGAnimatedNumberList,
                                      AnimatedNumberListAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedPointListAccessor, SVGAnimatedPointList,
                                      AnimatedPointListAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedOrientTypeAccessor, AnimatedOrientType,
                                      AnimatedOrientTypeAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedPreserveAspectRatioAccessor, SVGAnimatedPreserveAspectRatio,
                                      AnimatedPreserveAspectRatioAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedRectAccessor, SVGAnimatedRect, AnimatedRectAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedStringAccessor, SVGAnimatedString, AnimatedStringAnimator)
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedTransformListAccessor, SVGAnimatedTransformList,
                                      AnimatedTransformListAnimator)

  template <typename TOwner>
  class AnimatedLengthAccessor final : public AnimatedPropertyAccessor<TOwner, SVGAnimatedLength>
  {
    using Base = AnimatedPropertyAccessor<TOwner, SVGAnimatedLength>;

  public:
    using Base::Base;

    template <Ref<SVGAnimatedLength> TOwner::*property>
    KRYS_NODISCARD static const MemberAccessor<TOwner> &Singleton() noexcept
    {
      return Base::template Singleton<AnimatedLengthAccessor, property>();
    }

  private:
    KRYS_NODISCARD bool IsAnimatedLength() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD RefPtr<AttributeAnimator> CreateAnimator(TOwner &owner, const QualifiedName &attributeName,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated,
                                                            bool isAdditive) const noexcept final
    {
      LengthDirection lengthMode = Base::Property(owner)->BaseVal()->Value().Direction();
      return AnimatedLengthAnimator::Create(attributeName, Base::Property(owner), animationMode, calcMode,
                                            isAccumulated, isAdditive, lengthMode);
    }

    void AppendAnimatedInstance(TOwner &owner, AttributeAnimator &animator) const noexcept final
    {
      static_cast<AnimatedLengthAnimator &>(animator).AppendAnimatedInstance(Base::Property(owner));
    }
  };

  template <typename TOwner>
  class AnimatedLengthListAccessor final : public AnimatedPropertyAccessor<TOwner, SVGAnimatedLengthList>
  {
    using Base = AnimatedPropertyAccessor<TOwner, SVGAnimatedLengthList>;

  public:
    using Base::Base;

    template <Ref<SVGAnimatedLengthList> TOwner::*property>
    KRYS_NODISCARD static const MemberAccessor<TOwner> &Singleton() noexcept
    {
      return Base::template Singleton<AnimatedLengthListAccessor, property>();
    }

  private:
    KRYS_NODISCARD RefPtr<AttributeAnimator> CreateAnimator(TOwner &owner, const QualifiedName &attributeName,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated,
                                                            bool isAdditive) const noexcept final
    {
      return AnimatedLengthListAnimator::Create(attributeName, Base::Property(owner), animationMode, calcMode,
                                                isAccumulated, isAdditive, LengthDirection::Horizontal);
    }

    void AppendAnimatedInstance(TOwner &owner, AttributeAnimator &animator) const noexcept final
    {
      static_cast<AnimatedLengthListAnimator &>(animator).AppendAnimatedInstance(Base::Property(owner));
    }
  };

  /// @brief Reaches an animated enumeration; @p TEnum is the enumeration's type, which its animator needs.
  template <typename TOwner, typename TEnum>
  class AnimatedEnumerationAccessor final : public AnimatedPropertyAccessor<TOwner, SVGAnimatedEnumeration>
  {
    using Base = AnimatedPropertyAccessor<TOwner, SVGAnimatedEnumeration>;

  public:
    using Base::Base;

    template <Ref<SVGAnimatedEnumeration> TOwner::*property>
    KRYS_NODISCARD static const MemberAccessor<TOwner> &Singleton() noexcept
    {
      return Base::template Singleton<AnimatedEnumerationAccessor, property>();
    }

  private:
    KRYS_NODISCARD RefPtr<AttributeAnimator> CreateAnimator(TOwner &owner, const QualifiedName &attributeName,
                                                            AnimationMode animationMode, CalcMode calcMode,
                                                            bool isAccumulated,
                                                            bool isAdditive) const noexcept final
    {
      return AnimatedEnumerationAnimator<TEnum>::Create(attributeName, Base::Property(owner), animationMode,
                                                        calcMode, isAccumulated, isAdditive);
    }

    void AppendAnimatedInstance(TOwner &owner, AttributeAnimator &animator) const noexcept final
    {
      static_cast<AnimatedEnumerationAnimator<TEnum> &>(animator).AppendAnimatedInstance(
        Base::Property(owner));
    }
  };
}

namespace krys::web::svg
{
  KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR(AnimatedPathDataAccessor, AnimatedPathData, AnimatedPathDataAnimator)
}

#undef KRYS_SVG_ANIMATED_PROPERTY_ACCESSOR
