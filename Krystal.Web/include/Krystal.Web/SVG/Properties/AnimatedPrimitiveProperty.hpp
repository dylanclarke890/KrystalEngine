/*
 * Copyright (C) 2018-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedProperty.hpp"
#include "Krystal.Web/SVG/Properties/SharedPrimitiveProperty.hpp"

namespace krys::web::svg
{
  /// @brief An animated boolean, integer, number or string.
  template <typename TProperty>
  class AnimatedPrimitiveProperty : public AnimatedProperty
  {
  protected:
    const Ref<SharedPrimitiveProperty<TProperty>> _baseVal;
    mutable RefPtr<SharedPrimitiveProperty<TProperty>> _animVal;

  public:
    using ValueType = TProperty;

    KRYS_NODISCARD static Ref<AnimatedPrimitiveProperty> Create(SVGElement *contextElement) noexcept
    {
      return AdoptRef(*new AnimatedPrimitiveProperty(contextElement));
    }

    KRYS_NODISCARD static Ref<AnimatedPrimitiveProperty> Create(SVGElement *contextElement,
                                                                const TProperty &value) noexcept
    {
      return AdoptRef(*new AnimatedPrimitiveProperty(contextElement, value));
    }

    // Used by the DOM.
    ExceptionOr<void> SetBaseVal(const TProperty &baseVal) noexcept
    {
      _baseVal->SetValue(baseVal);
      CommitPropertyChange(nullptr);
      return {};
    }

    // Used by SVGElement::AttributeChanged().
    void SetBaseValInternal(const TProperty &baseVal) noexcept
    {
      _baseVal->SetValue(baseVal);
    }

    KRYS_NODISCARD const TProperty &BaseVal() const noexcept
    {
      return _baseVal->Value();
    }

    // Used by AttributeAnimator::progress.
    void SetAnimVal(const TProperty &animVal) noexcept
    {
      krys_assert(IsAnimating() && _animVal);
      _animVal->SetValue(animVal);
    }

    KRYS_NODISCARD const TProperty &AnimVal() const noexcept
    {
      krys_assert(!IsAnimating() || _animVal);
      return IsAnimating() ? _animVal->Value() : _baseVal->Value();
    }

    KRYS_NODISCARD TProperty &AnimVal() noexcept
    {
      krys_assert(!IsAnimating() || _animVal);
      return IsAnimating() ? _animVal->Value() : _baseVal->Value();
    }

    // Used when committing a change from the AnimatedProperty to the attribute.
    KRYS_NODISCARD DOMString BaseValAsString() const noexcept override
    {
      return _baseVal->ValueAsString();
    }

    // Used to apply the AttributeAnimator change to the target element.
    KRYS_NODISCARD DOMString AnimValAsString() const noexcept override
    {
      krys_assert(IsAnimating() && _animVal);
      return _animVal->ValueAsString();
    }

    // Managing the relationship with the owner.
    void SetDirty() noexcept override
    {
      _baseVal->SetDirty();
    }

    KRYS_NODISCARD bool IsDirty() const noexcept override
    {
      return _baseVal->IsDirty();
    }

    Maybe<DOMString> Synchronize() noexcept override
    {
      return _baseVal->Synchronize();
    }

    // Used by RenderSVGElements.
    KRYS_NODISCARD const TProperty &CurrentValue() const noexcept
    {
      krys_assert(!IsAnimating() || _animVal);
      return IsAnimating() ? _animVal->Value() : _baseVal->Value();
    }

    // Controlling the animation.
    void StartAnimation(AttributeAnimator &animator) noexcept override
    {
      if (_animVal)
      {
        _animVal->SetValue(_baseVal->Value());
      }
      else
      {
        EnsureAnimVal();
      }
      AnimatedProperty::StartAnimation(animator);
    }

    void StopAnimation(AttributeAnimator &animator) noexcept override
    {
      AnimatedProperty::StopAnimation(animator);
      if (!IsAnimating())
      {
        _animVal = nullptr;
      }
      else if (_animVal)
      {
        _animVal->SetValue(_baseVal->Value());
      }
    }

    // Controlling the instance animation.
    void InstanceStartAnimation(AttributeAnimator &animator, AnimatedProperty &animated) noexcept override
    {
      if (!IsAnimating())
      {
        _animVal = static_cast<AnimatedPrimitiveProperty &>(animated)._animVal;
      }
      AnimatedProperty::InstanceStartAnimation(animator, animated);
    }

    void InstanceStopAnimation(AttributeAnimator &animator) noexcept override
    {
      AnimatedProperty::InstanceStopAnimation(animator);
      if (!IsAnimating())
      {
        _animVal = nullptr;
      }
    }

  protected:
    AnimatedPrimitiveProperty(SVGElement *contextElement) noexcept
        : AnimatedProperty(contextElement), _baseVal(SharedPrimitiveProperty<TProperty>::Create())
    {
    }

    AnimatedPrimitiveProperty(SVGElement *contextElement, const TProperty &value) noexcept
        : AnimatedProperty(contextElement), _baseVal(SharedPrimitiveProperty<TProperty>::Create(value))
    {
    }

    RefPtr<SharedPrimitiveProperty<TProperty>> &EnsureAnimVal() noexcept
    {
      if (!_animVal)
      {
        _animVal = SharedPrimitiveProperty<TProperty>::Create(_baseVal->Value());
      }
      return _animVal;
    }
  };
}
