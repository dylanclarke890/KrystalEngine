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

#include "Krystal.Web/SVG/Animation/TransformInterpolation.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/Properties/AnimationAdditiveListFunction.hpp"
#include "Krystal.Web/SVG/SVGLengthList.hpp"
#include "Krystal.Web/SVG/SVGNumberList.hpp"
#include "Krystal.Web/SVG/SVGPointList.hpp"
#include "Krystal.Web/SVG/SVGTransformList.hpp"

namespace krys::web
{
  class SVGElement;
}

namespace krys::web::svg
{
  class AnimationLengthListFunction : public AnimationAdditiveListFunction<SVGLengthList>
  {
    using Base = AnimationAdditiveListFunction<SVGLengthList>;

  public:
    AnimationLengthListFunction(AnimationMode animationMode, CalcMode calcMode, bool isAccumulated,
                                bool isAdditive, LengthDirection lengthMode) noexcept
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

      const auto &fromItems = _animationMode == AnimationMode::To ? animated->Items() : _from->Items();
      const auto &toItems = _to->Items();
      const auto &toAtEndOfDurationItems = ToAtEndOfDuration()->Items();
      auto &animatedItems = animated->Items();
      LengthDirection lengthMode = animated->Direction();

      LengthContext lengthContext(&targetElement);
      for (size_t i = 0; i < toItems.size(); ++i)
      {
        auto unit = (i < fromItems.size() && progress < 0.5 ? fromItems : toItems)[i]->Value().Unit();

        float from = i < fromItems.size() ? fromItems[i]->Value().Value(lengthContext) : 0;
        float to = toItems[i]->Value().Value(lengthContext);
        float toAtEndOfDuration =
          i < toAtEndOfDurationItems.size() ? toAtEndOfDurationItems[i]->Value().Value(lengthContext) : 0;
        float value = animatedItems[i]->Value().Value(lengthContext);

        value = Base::Animate(progress, repeatCount, from, to, toAtEndOfDuration, value);
        animatedItems[i]->Value() =
          Length::FromUserUnits(lengthContext, lengthMode, value, unit).value_or(Length {lengthMode, value});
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

      LengthContext lengthContext(&targetElement);
      for (size_t i = 0; i < fromItems.size(); ++i)
      {
        const Length &fromValue = fromItems[i]->Value();
        Length &toValue = toItems[i]->Value();
        (void)toValue.SetUserUnits(lengthContext,
                                   toValue.Value(lengthContext) + fromValue.Value(lengthContext));
      }
    }
  };

  class AnimationNumberListFunction : public AnimationAdditiveListFunction<SVGNumberList>
  {
  public:
    using Base = AnimationAdditiveListFunction<SVGNumberList>;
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

      const auto &fromItems = _animationMode == AnimationMode::To ? animated->Items() : _from->Items();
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

  class AnimationPointListFunction : public AnimationAdditiveListFunction<SVGPointList>
  {
  public:
    using Base = AnimationAdditiveListFunction<SVGPointList>;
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

      const auto &fromItems = _animationMode == AnimationMode::To ? animated->Items() : _from->Items();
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

  class AnimationTransformListFunction : public AnimationAdditiveListFunction<SVGTransformList>
  {
  public:
    using Base = AnimationAdditiveListFunction<SVGTransformList>;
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

    // The distance between two transforms of the <animateTransform>'s type, for paced animation.
    KRYS_NODISCARD Maybe<float> CalculateDistance(SVGElement &, DOMStringView from,
                                                  DOMStringView to) const noexcept override
    {
      auto fromList = ParseTransformList(from);
      auto toList = ParseTransformList(to);
      if (!fromList || !toList || fromList->size() != 1 || toList->size() != 1
          || (*fromList)[0].Type() != (*toList)[0].Type() || (*fromList)[0].Type() == TransformType::Matrix)
      {
        return {};
      }
      return TransformDistance((*fromList)[0], (*toList)[0]);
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
      if (!animatedItems.empty() && (!_isAdditive || _animationMode == AnimationMode::To))
      {
        animated->ClearItems();
      }

      auto fromItemsSize = fromItems.size();

      constexpr static AffineTransform zerosAffineTransform = {0, 0, 0, 0, 0, 0};
      const Transform &to = toItems[0]->Value();
      const Transform zerosTransform = Transform(to.Type(), zerosAffineTransform);

      const Transform &from = fromItemsSize ? fromItems[0]->Value() : zerosTransform;
      Transform current = InterpolateTransforms(from, to, progress);

      if (_isAccumulated && repeatCount)
      {
        const Transform &toAtEndOfDuration =
          !toAtEndOfDurationItems.empty() ? toAtEndOfDurationItems[0]->Value() : zerosTransform;
        animatedItems.push_back(SVGTransform::Create(AddTransforms(current, toAtEndOfDuration, repeatCount)));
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

      to->SetValue(AddTransforms(from->Value(), to->Value()));
    }
  };
}
