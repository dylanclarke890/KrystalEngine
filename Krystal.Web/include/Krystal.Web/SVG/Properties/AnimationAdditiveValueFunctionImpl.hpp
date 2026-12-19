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

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/SVG/Angle.hpp"
#include "Krystal.Web/SVG/Length.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/PathData.hpp"
#include "Krystal.Web/SVG/Properties/AnimationAdditiveValueFunction.hpp"
#include "Krystal.Web/SVG/Properties/PropertyTraits.hpp"
#include <cmath>

namespace krys::web::svg
{
  class AnimatedAngleOrientAnimator;
  class AnimatedIntegerPairAnimator;
  class AnimatedNumberPairAnimator;

  class AnimationAngleFunction : public AnimationAdditiveValueFunction<Angle>
  {
    friend class AnimatedAngleOrientAnimator;

  public:
    using Base = AnimationAdditiveValueFunction<Angle>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &, DOMStringView, DOMStringView) noexcept override
    {
      // Values will be set by AnimatedAngleOrientAnimator.
      krys_debug_assert_msg(false, "The angle's values are set by its orient animator");
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount, Angle &animated) noexcept
    {
      float number = animated.Degrees();
      number = Base::Animate(progress, repeatCount, _from.Degrees(), _to.Degrees(),
                             ToAtEndOfDuration().Degrees(), number);
      animated.SetDegrees(number);
    }

  private:
    void AddFromAndToValues(SVGElement &) noexcept override
    {
      _to.SetDegrees(_to.Degrees() + _from.Degrees());
    }
  };

  class AnimationColorFunction : public AnimationAdditiveValueFunction<Colour>
  {
  public:
    using Base = AnimationAdditiveValueFunction<Colour>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = PropertyTraits<Colour>::FromString(targetElement, from);
      _to = PropertyTraits<Colour>::FromString(targetElement, to);
    }

    void SetToAtEndOfDurationValue(SVGElement &targetElement,
                                   DOMStringView toAtEndOfDuration) noexcept override
    {
      _toAtEndOfDuration = PropertyTraits<Colour>::FromString(targetElement, toAtEndOfDuration);
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount, Colour &animated) noexcept
    {
      auto simpleAnimated = animated.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
      auto simpleFrom = _animationMode == AnimationMode::To
                          ? simpleAnimated
                          : _from.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
      auto simpleTo = _to.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
      auto simpleToAtEndOfDuration = ToAtEndOfDuration().ToColourTypeLossy<SRGBA<uint8>>().Resolved();

      float red = Base::Animate(progress, repeatCount, simpleFrom.Red, simpleTo.Red,
                                simpleToAtEndOfDuration.Red, simpleAnimated.Red);
      float green = Base::Animate(progress, repeatCount, simpleFrom.Green, simpleTo.Green,
                                  simpleToAtEndOfDuration.Green, simpleAnimated.Green);
      float blue = Base::Animate(progress, repeatCount, simpleFrom.Blue, simpleTo.Blue,
                                 simpleToAtEndOfDuration.Blue, simpleAnimated.Blue);
      float alpha = Base::Animate(progress, repeatCount, simpleFrom.Alpha, simpleTo.Alpha,
                                  simpleToAtEndOfDuration.Alpha, simpleAnimated.Alpha);

      animated = CreateFromComponentsClamping<SRGBA<uint8>>(std::lround(red), std::lround(green),
                                                            std::lround(blue), std::lround(alpha));
    }

    KRYS_NODISCARD Maybe<float> CalculateDistance(SVGElement &, DOMStringView from,
                                                  DOMStringView to) const noexcept override;

  private:
    void AddFromAndToValues(SVGElement &) noexcept override
    {
      auto simpleFrom = _from.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
      auto simpleTo = _to.ToColourTypeLossy<SRGBA<uint8>>().Resolved();

      // Ignores any alpha and sets alpha on result to 100% opaque.
      _to = CreateFromComponentsClamping<SRGBA<uint8>>(
        simpleTo.Red + simpleFrom.Red, simpleTo.Green + simpleFrom.Green, simpleTo.Blue + simpleFrom.Blue);
    }
  };

  class AnimationIntegerFunction final : public AnimationAdditiveValueFunction<int32>
  {
    friend class AnimatedIntegerPairAnimator;

  public:
    using Base = AnimationAdditiveValueFunction<int32>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = PropertyTraits<int32>::FromString(targetElement, from);
      _to = PropertyTraits<int32>::FromString(targetElement, to);
    }

    void SetToAtEndOfDurationValue(SVGElement &targetElement, DOMStringView toAtEndOfDuration) noexcept final
    {
      _toAtEndOfDuration = PropertyTraits<int32>::FromString(targetElement, toAtEndOfDuration);
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount, int32 &animated) noexcept
    {
      animated = static_cast<int32>(
        std::roundf(Base::Animate(progress, repeatCount, static_cast<float>(_from), static_cast<float>(_to),
                                  static_cast<float>(ToAtEndOfDuration()), static_cast<float>(animated))));
    }

    KRYS_NODISCARD Maybe<float> CalculateDistance(SVGElement &, DOMStringView,
                                                  DOMStringView) const noexcept final;

  private:
    void AddFromAndToValues(SVGElement &) noexcept final
    {
      _to += _from;
    }
  };

  class AnimationLengthFunction : public AnimationAdditiveValueFunction<Length>
  {
    using Base = AnimationAdditiveValueFunction<Length>;

  private:
    LengthDirection _lengthMode;

  public:
    AnimationLengthFunction(AnimationMode animationMode, CalcMode calcMode, bool isAccumulated,
                            bool isAdditive, LengthDirection lengthMode) noexcept
        : Base(animationMode, calcMode, isAccumulated, isAdditive), _lengthMode(lengthMode)
    {
    }

    void SetFromAndToValues(SVGElement &, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = Length(_lengthMode, from);
      _to = Length(_lengthMode, to);
    }

    void SetToAtEndOfDurationValue(SVGElement &, DOMStringView toAtEndOfDuration) noexcept override
    {
      _toAtEndOfDuration = Length(_lengthMode, toAtEndOfDuration);
    }

    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount, Length &animated) noexcept
    {
      LengthContext lengthContext(&targetElement);
      auto unit = progress < 0.5 ? _from.Unit() : _to.Unit();

      float from = (_animationMode == AnimationMode::To ? animated : _from).Value(lengthContext);
      float to = _to.Value(lengthContext);
      float toAtEndOfDuration = ToAtEndOfDuration().Value(lengthContext);
      float value = animated.Value(lengthContext);

      value = Base::Animate(progress, repeatCount, from, to, toAtEndOfDuration, value);
      animated =
        Length::FromUserUnits(lengthContext, _lengthMode, value, unit).value_or(Length {_lengthMode, value});
    }

    KRYS_NODISCARD Maybe<float> CalculateDistance(SVGElement &targetElement, DOMStringView from,
                                                  DOMStringView to) const noexcept override
    {
      LengthContext lengthContext(&targetElement);
      auto fromLength = Length(_lengthMode, from);
      auto toLength = Length(_lengthMode, to);
      return std::abs(toLength.Value(lengthContext) - fromLength.Value(lengthContext));
    }

  private:
    void AddFromAndToValues(SVGElement &targetElement) noexcept override
    {
      LengthContext lengthContext(&targetElement);
      (void)_to.SetUserUnits(lengthContext, _to.Value(lengthContext) + _from.Value(lengthContext));
    }
  };

  class AnimationNumberFunction : public AnimationAdditiveValueFunction<float>
  {
    friend class AnimatedNumberPairAnimator;

  public:
    using Base = AnimationAdditiveValueFunction<float>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = PropertyTraits<float>::FromString(targetElement, from);
      _to = PropertyTraits<float>::FromString(targetElement, to);
    }

    void SetToAtEndOfDurationValue(SVGElement &targetElement,
                                   DOMStringView toAtEndOfDuration) noexcept override
    {
      _toAtEndOfDuration = PropertyTraits<float>::FromString(targetElement, toAtEndOfDuration);
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount, float &animated) noexcept
    {
      float from = _animationMode == AnimationMode::To ? animated : _from;
      animated = Base::Animate(progress, repeatCount, from, _to, ToAtEndOfDuration(), animated);
    }

    KRYS_NODISCARD Maybe<float> CalculateDistance(SVGElement &, DOMStringView from,
                                                  DOMStringView to) const noexcept override;

  private:
    void AddFromAndToValues(SVGElement &) noexcept override
    {
      _to += _from;
    }
  };

  class AnimationRectFunction : public AnimationAdditiveValueFunction<RectF>
  {
  public:
    using Base = AnimationAdditiveValueFunction<RectF>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &targetElement, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = PropertyTraits<RectF>::FromString(targetElement, from);
      _to = PropertyTraits<RectF>::FromString(targetElement, to);
    }

    void SetToAtEndOfDurationValue(SVGElement &targetElement,
                                   DOMStringView toAtEndOfDuration) noexcept override
    {
      _toAtEndOfDuration = PropertyTraits<RectF>::FromString(targetElement, toAtEndOfDuration);
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount, RectF &animated) noexcept
    {
      RectF from = _animationMode == AnimationMode::To ? animated : _from;

      float x =
        Base::Animate(progress, repeatCount, from.X(), _to.X(), ToAtEndOfDuration().X(), animated.X());
      float y =
        Base::Animate(progress, repeatCount, from.Y(), _to.Y(), ToAtEndOfDuration().Y(), animated.Y());
      float width = Base::Animate(progress, repeatCount, from.Width(), _to.Width(),
                                  ToAtEndOfDuration().Width(), animated.Width());
      float height = Base::Animate(progress, repeatCount, from.Height(), _to.Height(),
                                   ToAtEndOfDuration().Height(), animated.Height());

      animated = {x, y, width, height};
    }

  private:
    void AddFromAndToValues(SVGElement &) noexcept override
    {
      _to += _from;
    }
  };
}

namespace krys::web::svg
{
  /// @brief Animates path data: paths with the same commands interpolate, others are discrete.
  /// @see https://svgwg.org/svg2-draft/paths.html#TheDProperty
  class PathDataAnimationFunction : public AnimationAdditiveValueFunction<PathData>
  {
  public:
    using Base = AnimationAdditiveValueFunction<PathData>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &, DOMStringView from, DOMStringView to) noexcept override
    {
      _from = PathData(from);
      _to = PathData(to);
    }

    void SetToAtEndOfDurationValue(SVGElement &, DOMStringView toAtEndOfDuration) noexcept override
    {
      _toAtEndOfDuration = PathData(toAtEndOfDuration);
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount, PathData &animated) noexcept
    {
      // A to animation goes from the underlying value, and a by animation (with no from value) from zero
      // with the underlying value added.
      PathData underlying = animated;
      PathData from = _animationMode == AnimationMode::To ? underlying : _from;
      bool fromZero = from.IsEmpty();
      if (fromZero)
      {
        List<PathSegment> zero;
        for (const auto &segment : _to.Segments())
        {
          zero.push_back({.Command = segment.Command, .Relative = segment.Relative});
        }
        from = PathData(krys::move(zero));
      }

      if (auto blended = PathData::Blend(from, _to, progress))
      {
        animated = krys::move(*blended);
      }
      else
      {
        animated = progress < 0.5f ? from : _to;
      }

      if (fromZero || (_isAdditive && _animationMode != AnimationMode::To))
      {
        (void)animated.Add(underlying);
      }

      if (_isAccumulated && repeatCount)
      {
        (void)animated.Add(ToAtEndOfDuration(), repeatCount);
      }
    }

  private:
    void AddFromAndToValues(SVGElement &) noexcept override
    {
      (void)_to.Add(_from);
    }
  };
}
