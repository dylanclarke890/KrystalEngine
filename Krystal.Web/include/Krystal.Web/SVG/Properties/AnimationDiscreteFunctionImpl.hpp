/*
 * Copyright (C) 2019-2021 Apple Inc. All rights reserved.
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

#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"
#include "Krystal.Web/SVG/Properties/AnimationDiscreteFunction.hpp"
#include "Krystal.Web/SVG/Properties/PropertyTraits.hpp"
#include "Krystal.Web/SVG/SVGMarkerTypes.hpp"

namespace krys::web::svg
{
  class AnimatedAngleOrientAnimator;

  class AnimationBooleanFunction : public AnimationDiscreteFunction<bool>
  {
  public:
    using Base = AnimationDiscreteFunction<bool>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = PropertyTraits<bool>::FromString(targetElement, from);
      _to = PropertyTraits<bool>::FromString(targetElement, to);
    }
  };

  template <typename TEnum>
  class AnimationEnumerationFunction : public AnimationDiscreteFunction<TEnum>
  {
    using Base = AnimationDiscreteFunction<TEnum>;
    using Base::_from;
    using Base::_to;

  public:
    using Base::Base;

    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = PropertyTraits<TEnum>::FromString(targetElement, from);
      _to = PropertyTraits<TEnum>::FromString(targetElement, to);
    }
  };

  class AnimationOrientTypeFunction : public AnimationDiscreteFunction<SVGMarkerOrientType>
  {
    friend class AnimatedAngleOrientAnimator;

  public:
    using Base = AnimationDiscreteFunction<SVGMarkerOrientType>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &, DOMStringView, DOMStringView) noexcept override
    {
      // Values will be set by AnimatedAngleOrientAnimator.
      krys_debug_assert_msg(false, "The orient type's values are set by its orient animator");
    }
  };

  class AnimationPreserveAspectRatioFunction : public AnimationDiscreteFunction<PreserveAspectRatio>
  {
  public:
    using Base = AnimationDiscreteFunction<PreserveAspectRatio>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = PreserveAspectRatio::FromAttribute(from);
      _to = PreserveAspectRatio::FromAttribute(to);
    }
  };

  class AnimationStringFunction : public AnimationDiscreteFunction<DOMString>
  {
  public:
    using Base = AnimationDiscreteFunction<DOMString>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = DOMString(from);
      _to = DOMString(to);
    }
  };
}
