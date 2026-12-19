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

#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/Properties/SVGAnimationAdditiveListFunction.hpp"
#include "Krystal.Web/SVG/SVGLengthList.hpp"
#include "Krystal.Web/SVG/SVGNumberList.hpp"
#include "Krystal.Web/SVG/SVGPointList.hpp"
#include "Krystal.Web/SVG/SVGTransformDistance.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"

namespace krys::web
{
  class SVGElement;

  class SVGAnimationLengthListFunction : public SVGAnimationAdditiveListFunction<SVGLengthList>
  {
    using Base = SVGAnimationAdditiveListFunction<SVGLengthList>;

  public:
    SVGAnimationLengthListFunction(svg::AnimationMode animationMode, svg::CalcMode calcMode,
                                   bool isAccumulated, bool isAdditive,
                                   svg::LengthDirection lengthMode) noexcept
        : Base(animationMode, calcMode, isAccumulated, isAdditive, lengthMode)
    {
    }

    void SetFromAndToValues(SVGElement &, DOMStringView from, DOMStringView to) noexcept override
    {
      (void)_from->Parse(from);
      (void)_to->Parse(to);
    }

    void SetToAtEndOfDurationValue(SVGElement &, DOMStringView toAtEndOfDuration) noexcept override
    {
      (void)_toAtEndOfDuration->Parse(toAtEndOfDuration);
    }

    void Animate(SVGElement &targetElement, float progress, uint32 repeatCount,
                 RefPtr<SVGLengthList> &animated) noexcept
    {
      if (!AdjustAnimatedList(_animationMode, progress, animated))
      {
        return;
      }

      const auto &fromItems = _animationMode == svg::AnimationMode::To ? animated->Items() : _from->Items();
      const auto &toItems = _to->Items();
      const auto &toAtEndOfDurationItems = ToAtEndOfDuration()->Items();
      auto &animatedItems = animated->Items();
      svg::LengthDirection lengthMode = animated->Direction();

      svg::LengthContext lengthContext(&targetElement);
      for (size_t i = 0; i < toItems.size(); ++i)
      {
        auto unit = (i < fromItems.size() && progress < 0.5 ? fromItems : toItems)[i]->Value().Unit();

        float from = i < fromItems.size() ? fromItems[i]->Value().Value(lengthContext) : 0;
        float to = toItems[i]->Value().Value(lengthContext);
        float toAtEndOfDuration =
          i < toAtEndOfDurationItems.size() ? toAtEndOfDurationItems[i]->Value().Value(lengthContext) : 0;
        float value = animatedItems[i]->Value().Value(lengthContext);

        value = Base::Animate(progress, repeatCount, from, to, toAtEndOfDuration, value);
        animatedItems[i]->Value() = svg::Length::FromUserUnits(lengthContext, lengthMode, value, unit)
                                      .value_or(svg::Length {lengthMode, value});
      }
    }

  private:
    void AddFromAndToValues(SVGElement &targetElement) noexcept override
    {
      const auto &fromItems = _from->Items();
      const auto &toItems = _to->Items();

      if (fromItems.empty() || fromItems.size() != toItems.size())
      {
        return;
      }

      svg::LengthContext lengthContext(&targetElement);
      for (size_t i = 0; i < fromItems.size(); ++i)
      {
        const svg::Length &fromValue = fromItems[i]->Value();
        svg::Length &toValue = toItems[i]->Value();
        (void)toValue.SetUserUnits(lengthContext,
                                   toValue.Value(lengthContext) + fromValue.Value(lengthContext));
      }
    }
  };

  class SVGAnimationNumberListFunction : public SVGAnimationAdditiveListFunction<SVGNumberList>
  {
  public:
    using Base = SVGAnimationAdditiveListFunction<SVGNumberList>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &, DOMStringView from, DOMStringView to) noexcept override
    {
      (void)_from->Parse(from);
      (void)_to->Parse(to);
    }

    void SetToAtEndOfDurationValue(SVGElement &, DOMStringView toAtEndOfDuration) noexcept override
    {
      (void)_toAtEndOfDuration->Parse(toAtEndOfDuration);
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount, RefPtr<SVGNumberList> &animated) noexcept
    {
      if (!AdjustAnimatedList(_animationMode, progress, animated))
      {
        return;
      }

      const auto &fromItems = _animationMode == svg::AnimationMode::To ? animated->Items() : _from->Items();
      const auto &toItems = _to->Items();
      const auto &toAtEndOfDurationItems = ToAtEndOfDuration()->Items();
      auto &animatedItems = animated->Items();

      for (size_t i = 0; i < toItems.size(); ++i)
      {
        float from = i < fromItems.size() ? fromItems[i]->Value() : 0;
        float to = toItems[i]->Value();
        float toAtEndOfDuration = i < toAtEndOfDurationItems.size() ? toAtEndOfDurationItems[i]->Value() : 0;

        float &value = animatedItems[i]->Value();
        value = Base::Animate(progress, repeatCount, from, to, toAtEndOfDuration, value);
      }
    }

  private:
    void AddFromAndToValues(SVGElement &) noexcept override
    {
      const auto &fromItems = _from->Items();
      auto &toItems = _to->Items();

      if (fromItems.empty() || fromItems.size() != toItems.size())
      {
        return;
      }

      for (size_t i = 0; i < fromItems.size(); ++i)
      {
        toItems[i]->SetValue(fromItems[i]->Value() + toItems[i]->Value());
      }
    }
  };

  class SVGAnimationPointListFunction : public SVGAnimationAdditiveListFunction<SVGPointList>
  {
  public:
    using Base = SVGAnimationAdditiveListFunction<SVGPointList>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &, DOMStringView from, DOMStringView to) noexcept override
    {
      (void)_from->Parse(from);
      (void)_to->Parse(to);
    }

    void SetToAtEndOfDurationValue(SVGElement &, DOMStringView toAtEndOfDuration) noexcept override
    {
      (void)_toAtEndOfDuration->Parse(toAtEndOfDuration);
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount, RefPtr<SVGPointList> &animated) noexcept
    {
      if (!AdjustAnimatedList(_animationMode, progress, animated))
      {
        return;
      }

      const auto &fromItems = _animationMode == svg::AnimationMode::To ? animated->Items() : _from->Items();
      const auto &toItems = _to->Items();
      const auto &toAtEndOfDurationItems = ToAtEndOfDuration()->Items();
      auto &animatedItems = animated->Items();

      for (size_t i = 0; i < toItems.size(); ++i)
      {
        PointF from = i < fromItems.size() ? fromItems[i]->Value() : PointF();
        PointF to = toItems[i]->Value();
        PointF toAtEndOfDuration =
          i < toAtEndOfDurationItems.size() ? toAtEndOfDurationItems[i]->Value() : PointF();
        PointF &animatedPoint = animatedItems[i]->Value();

        float animatedX =
          Base::Animate(progress, repeatCount, from.X(), to.X(), toAtEndOfDuration.X(), animatedPoint.X());
        float animatedY =
          Base::Animate(progress, repeatCount, from.Y(), to.Y(), toAtEndOfDuration.Y(), animatedPoint.Y());

        animatedPoint = {animatedX, animatedY};
      }
    }

  private:
    void AddFromAndToValues(SVGElement &) noexcept override
    {
      const auto &fromItems = _from->Items();
      auto &toItems = _to->Items();

      if (fromItems.empty() || fromItems.size() != toItems.size())
      {
        return;
      }

      for (size_t i = 0; i < fromItems.size(); ++i)
      {
        toItems[i]->SetValue(fromItems[i]->Value() + toItems[i]->Value());
      }
    }
  };

  class SVGAnimationTransformListFunction : public SVGAnimationAdditiveListFunction<SVGTransformList>
  {
  public:
    using Base = SVGAnimationAdditiveListFunction<SVGTransformList>;
    using Base::Base;

    void SetFromAndToValues(SVGElement &, DOMStringView from, DOMStringView to) noexcept override
    {
      _from->Parse(from);
      _to->Parse(to);
    }

    void SetToAtEndOfDurationValue(SVGElement &, DOMStringView toAtEndOfDuration) noexcept override
    {
      _toAtEndOfDuration->Parse(toAtEndOfDuration);
    }

    void Animate(SVGElement &, float progress, uint32 repeatCount,
                 RefPtr<SVGTransformList> &animated) noexcept
    {
      // Pass false to 'resizeAnimatedIfNeeded', as the special post-multiplication behavior of
      // <animateTransform> needs to be respected below.
      if (!AdjustAnimatedList(_animationMode, progress, animated, false))
      {
        return;
      }

      // Spec: To animations provide specific functionality to get a smooth change from the underlying
      // value to the 'to' attribute value, which conflicts mathematically with the requirement for
      // additive transform animations to be post-multiplied. As a consequence, in SVG 1.1 the behavior
      // of to animations for 'animateTransform' is undefined.
      const auto &fromItems = _from->Items();
      const auto &toItems = _to->Items();
      const auto &toAtEndOfDurationItems = ToAtEndOfDuration()->Items();
      auto &animatedItems = animated->Items();

      // Never resize the animatedList to the _to size, instead either clear the list
      // or append to it.
      if (!animatedItems.empty() && (!_isAdditive || _animationMode == svg::AnimationMode::To))
      {
        animated->ClearItems();
      }

      auto fromItemsSize = fromItems.size();

      constexpr static AffineTransform zerosAffineTransform = {0, 0, 0, 0, 0, 0};
      const svg::Transform &to = toItems[0]->Value();
      const svg::Transform zerosTransform = svg::Transform(to.Type(), zerosAffineTransform);

      const svg::Transform &from = fromItemsSize ? fromItems[0]->Value() : zerosTransform;
      svg::Transform current =
        SVGTransformDistance(from, to).ScaledDistance(progress).AddToSVGTransform(from);

      if (_isAccumulated && repeatCount)
      {
        const svg::Transform &toAtEndOfDuration =
          !toAtEndOfDurationItems.empty() ? toAtEndOfDurationItems[0]->Value() : zerosTransform;
        animatedItems.push_back(SVGTransform::Create(
          SVGTransformDistance::AddSVGTransforms(current, toAtEndOfDuration, repeatCount)));
      }
      else
      {
        animatedItems.push_back(SVGTransform::Create(current));
      }
    }

  private:
    void AddFromAndToValues(SVGElement &) noexcept override
    {
      const auto &fromItems = _from->Items();
      auto &toItems = _to->Items();

      if (fromItems.empty() || fromItems.size() != toItems.size())
      {
        return;
      }

      krys_debug_assert(fromItems.size() == 1);
      const Ref<SVGTransform> &from = fromItems[0];
      Ref<SVGTransform> &to = toItems[0];

      to->SetValue(SVGTransformDistance::AddSVGTransforms(from->Value(), to->Value()));
    }
  };
}
