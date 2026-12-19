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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedProperty.hpp"
#include "Krystal.Web/SVG/Properties/Property.hpp"
#include <utility>

namespace krys::web::svg
{
  /// @brief An animated value property (an angle, length, rectangle or `preserveAspectRatio`), whose base and
  /// animated values are `TProperty`s the DOM can hold.
  template <typename TProperty>
  class AnimatedValueProperty : public AnimatedProperty
  {
  protected:
    Ref<TProperty> _baseVal;
    mutable RefPtr<TProperty> _animVal;

  public:
    using ValueType = typename TProperty::ValueType;

    template <typename... TArgs>
    KRYS_NODISCARD static Ref<AnimatedValueProperty> Create(SVGElement *contextElement,
                                                            TArgs &&...arguments) noexcept
    {
      return AdoptRef(*new AnimatedValueProperty(contextElement, std::forward<TArgs>(arguments)...));
    }

    ~AnimatedValueProperty() noexcept override
    {
      _baseVal->Detach();
      if (_animVal)
      {
        _animVal->Detach();
      }
    }

    // Used by SVGElement::AttributeChanged().
    void SetBaseValInternal(const ValueType &baseVal) noexcept
    {
      _baseVal->SetValue(baseVal);
      if (_animVal)
      {
        _animVal->SetValue(baseVal);
      }
    }

    // Used by the DOM.
    KRYS_NODISCARD const Ref<TProperty> &BaseVal() const noexcept
    {
      return _baseVal;
    }

    KRYS_NODISCARD Ref<TProperty> &BaseVal() noexcept
    {
      return _baseVal;
    }

    // Used by SVGAnimator::progress.
    void SetAnimVal(const ValueType &animVal) noexcept
    {
      krys_assert(IsAnimating() && _animVal);
      _animVal->SetValue(animVal);
    }

    // Used by the DOM.
    KRYS_NODISCARD const RefPtr<TProperty> &AnimVal() const noexcept
    {
      return const_cast<AnimatedValueProperty *>(this)->EnsureAnimVal();
    }

    // Called by AnimatedPropertyAnimator to pass the animVal to the AnimationFunction::progress.
    KRYS_NODISCARD RefPtr<TProperty> &AnimVal() noexcept
    {
      return EnsureAnimVal();
    }

    // Used when committing a change from the AnimatedProperty to the attribute.
    KRYS_NODISCARD DOMString BaseValAsString() const noexcept override
    {
      return _baseVal->ValueAsString();
    }

    // Used to apply the SVGAnimator change to the target element.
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
    KRYS_NODISCARD const ValueType &CurrentValue() const noexcept
    {
      krys_assert(!IsAnimating() || _animVal);
      return (IsAnimating() ? *_animVal : *_baseVal).Value();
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
      if (_animVal)
      {
        _animVal->SetValue(_baseVal->Value());
      }
    }

    // Controlling the instance animation.
    void InstanceStartAnimation(AttributeAnimator &animator, AnimatedProperty &animated) noexcept override
    {
      if (!IsAnimating())
      {
        _animVal = static_cast<AnimatedValueProperty &>(animated).AnimVal();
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
    // The packed arguments are used in TProperty creation, for example passing
    // LengthDirection to SVGLength.
    template <typename... TArgs>
    AnimatedValueProperty(SVGElement *contextElement, TArgs &&...arguments) noexcept
        : AnimatedProperty(contextElement),
          _baseVal(
            TProperty::Create(this, PropertyAccess::ReadWrite, ValueType(std::forward<TArgs>(arguments)...)))
    {
    }

    template <typename... TArgs>
    AnimatedValueProperty(SVGElement *contextElement, PropertyAccess access, TArgs &&...arguments) noexcept
        : AnimatedProperty(contextElement),
          _baseVal(TProperty::Create(this, access, ValueType(std::forward<TArgs>(arguments)...)))
    {
    }

    RefPtr<TProperty> &EnsureAnimVal() noexcept
    {
      if (!_animVal)
      {
        _animVal = TProperty::Create(this, PropertyAccess::ReadOnly, _baseVal->Value());
      }
      return _animVal;
    }

    // Called when _baseVal changes.
    void CommitPropertyChange(Property *property) noexcept override
    {
      if (_animVal)
      {
        _animVal->SetValue(_baseVal->Value());
      }
      AnimatedProperty::CommitPropertyChange(property);
    }
  };
}
