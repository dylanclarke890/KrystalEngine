/*
 * Copyright (C) 2012 Nokia Corporation and/or its subsidiary(-ies)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Booey/Compositing/TextureMapperAnimation.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerKeyframeValueList.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"
#include <algorithm>
#include <cmath>

namespace krys::boo
{
  namespace
  {
    KRYS_NODISCARD List<krys::FilterFunction> ApplyFilterAnimation(Span<const krys::FilterFunction> from,
                                                                   Span<const krys::FilterFunction> to,
                                                                   double progress) noexcept
    {
      // First frame of an animation.
      if (!progress)
      {
        return List<krys::FilterFunction>(from.begin(), from.end());
      }

      // Last frame of an animation.
      if (progress == 1 || (!from.empty() && !to.empty() && !web::FunctionKindsMatch(from, to)))
      {
        return List<krys::FilterFunction>(to.begin(), to.end());
      }

      // A function missing from one list is blended with the identity.
      const auto size = std::max(from.size(), to.size());
      List<krys::FilterFunction> functions;
      functions.reserve(size);
      for (size_t i = 0; i < size; ++i)
      {
        functions.push_back(web::Blend(i < from.size() ? &from[i] : nullptr, i < to.size() ? &to[i] : nullptr,
                                       web::BlendingContext(progress)));
      }
      return functions;
    }

    KRYS_NODISCARD bool ShouldReverseAnimationValue(web::PlaybackDirection direction,
                                                    int32 loopCount) noexcept
    {
      using Direction = web::PlaybackDirection;
      return (direction == Direction::Alternate && loopCount & 1)
             || (direction == Direction::AlternateReverse && !(loopCount & 1))
             || direction == Direction::Reverse;
    }

    KRYS_NODISCARD double NormalizedAnimationValue(double runningTime, double duration,
                                                   web::PlaybackDirection direction,
                                                   double iterationCount) noexcept
    {
      if (!duration)
      {
        return 0;
      }

      const auto loopCount = static_cast<int32>(runningTime / duration);
      const double lastFullLoop = duration * static_cast<double>(loopCount);
      const double remainder = runningTime - lastFullLoop;
      // Ignore remainder when we've reached the end of animation.
      const double normalized = (loopCount == iterationCount) ? 1.0 : (remainder / duration);

      return ShouldReverseAnimationValue(direction, loopCount) ? 1 - normalized : normalized;
    }

    /// @brief The directed progress at the end of the last iteration: where a fractional count stops it in
    /// its last iteration, or the whole of the last iteration.
    /// @see https://drafts.csswg.org/web-animations-1/#calculating-the-simple-iteration-progress
    KRYS_NODISCARD double NormalizedAnimationValueForFillsForwards(double iterationCount,
                                                                   web::PlaybackDirection direction) noexcept
    {
      double wholeIterations = 0;
      const double fraction = std::modf(iterationCount, &wholeIterations);
      const bool endsMidIteration = fraction || !iterationCount;
      const double progress = endsMidIteration ? fraction : 1;
      const auto lastIteration = static_cast<int32>(endsMidIteration ? wholeIterations : wholeIterations - 1);
      return ShouldReverseAnimationValue(direction, lastIteration) ? 1 - progress : progress;
    }

    KRYS_NODISCARD float ApplyOpacityAnimation(float fromOpacity, float toOpacity, double progress) noexcept
    {
      // Optimization: special case the edge values (0 and 1).
      if (progress == 1.0)
      {
        return toOpacity;
      }

      if (!progress)
      {
        return fromOpacity;
      }

      return static_cast<float>(fromOpacity + progress * (toOpacity - fromOpacity));
    }

    KRYS_NODISCARD TransformationMatrix ApplyTransformAnimation(const web::TransformOperations &from,
                                                                const web::TransformOperations &to,
                                                                double progress) noexcept
    {
      TransformationMatrix matrix;

      // First frame of an animation.
      if (!progress)
      {
        from.Apply(matrix);
        return matrix;
      }

      // Last frame of an animation.
      if (progress == 1)
      {
        to.Apply(matrix);
        return matrix;
      }

      web::Blend(from, to, web::BlendingContext(progress)).Apply(matrix);
      return matrix;
    }
  }

  TextureMapperAnimation::TextureMapperAnimation(utf8_stringview name,
                                                 const web::GraphicsLayerKeyframeValueList &keyframes,
                                                 const web::GraphicsLayerAnimation &animation,
                                                 MonotonicTime::duration now, web::Seconds offset) noexcept
      : _name(name), _keyframes(keyframes), _easing(animation.Easing),
        _keyframeEasing(animation.KeyframeEasing), _playbackRate(animation.PlaybackRate),
        _iterationCount(animation.Iterations), _duration(animation.IterationDuration),
        _direction(animation.Direction), _fillsForwards(animation.FillsForwards()), _totalRunningTime(offset),
        _lastRefreshedTime(now), _state(State::Playing)
  {
  }

  void TextureMapperAnimation::Apply(ApplicationResult &applicationResults, MonotonicTime::duration time,
                                     KeepInternalState keepInternalState) noexcept
  {
    auto oldLastRefreshedTime = _lastRefreshedTime;
    auto oldTotalRunningTime = _totalRunningTime;
    auto oldState = _state;

    struct RestoreInternalState
    {
      TextureMapperAnimation &Animation;
      KeepInternalState Keep;
      MonotonicTime::duration LastRefreshedTime;
      web::Seconds TotalRunningTime;
      State OldState;

      ~RestoreInternalState() noexcept
      {
        if (Keep == KeepInternalState::Yes)
        {
          Animation._lastRefreshedTime = LastRefreshedTime;
          Animation._totalRunningTime = TotalRunningTime;
          Animation._state = OldState;
        }
      }
    } maybeRestoreInternalState {*this, keepInternalState, oldLastRefreshedTime, oldTotalRunningTime,
                                 oldState};

    // Even when _state == State::Stopped && !_fillsForwards, we should calculate the last value to avoid a
    // flash.

    auto totalRunningTime = ComputeTotalRunningTime(time);
    // Played backwards, it can pass its start before the main thread stops it.
    double normalizedValue = NormalizedAnimationValue(std::max(0.0, totalRunningTime.count()), _duration,
                                                      _direction, _iterationCount);

    // An infinite animation never gets there.
    if (totalRunningTime.count() >= _duration * _iterationCount)
    {
      _state = State::Stopped;
      _pauseTime = {};
      normalizedValue = NormalizedAnimationValueForFillsForwards(_iterationCount, _direction);
    }

    applicationResults.HasRunningAnimations |= (_state == State::Playing);

    // The effect's easing applies to the iteration's progress, then the interval's easing between its
    // keyframes. An easing can overshoot, in which case the first or last interval extrapolates.
    // @see https://drafts.csswg.org/web-animations-1/#calculating-the-transformed-progress
    // @see https://drafts.csswg.org/web-animations-1/#the-effect-value-of-a-keyframe-animation-effect
    const double progress = _easing.TransformProgress(normalizedValue, _duration);
    size_t interval = 0;
    while (interval + 2 < _keyframes.Size() && progress >= _keyframes.At(interval + 1).KeyTime)
    {
      ++interval;
    }
    const auto &from = _keyframes.At(interval);
    const auto &to = _keyframes.At(interval + 1);
    const double length = to.KeyTime - from.KeyTime;
    double intervalProgress = length ? (progress - from.KeyTime) / length : 1;
    if (const auto &easing = from.Easing ? from.Easing : _keyframeEasing)
    {
      intervalProgress = easing->TransformProgress(intervalProgress, _duration);
    }
    ApplyInternal(applicationResults, from, to, static_cast<float>(intervalProgress));
  }

  void TextureMapperAnimation::Pause(web::Seconds offset) noexcept
  {
    _state = State::Paused;
    _pauseTime = offset;
    _suspended = false;
  }

  void TextureMapperAnimation::Suspend(MonotonicTime::duration time) noexcept
  {
    if (_state != State::Playing)
    {
      return;
    }
    Pause(ComputeTotalRunningTime(time));
    _suspended = true;
  }

  void TextureMapperAnimation::Resume(MonotonicTime::duration now) noexcept
  {
    if (!_suspended)
    {
      return;
    }
    // It goes on from the running time it was held at.
    _state = State::Playing;
    _totalRunningTime = _pauseTime;
    _pauseTime = {};
    _lastRefreshedTime = now;
    _suspended = false;
  }

  web::Seconds TextureMapperAnimation::ComputeTotalRunningTime(MonotonicTime::duration time) noexcept
  {
    if (_state == State::Paused)
    {
      return _pauseTime;
    }

    auto oldLastRefreshedTime = _lastRefreshedTime;
    _lastRefreshedTime = time;
    // Animation time passes at the playback rate.
    _totalRunningTime += web::Seconds(_lastRefreshedTime - oldLastRefreshedTime) * _playbackRate;
    return _totalRunningTime;
  }

  void TextureMapperAnimation::ApplyInternal(ApplicationResult &applicationResults,
                                             const web::GraphicsLayerKeyframe &from,
                                             const web::GraphicsLayerKeyframe &to, float progress) noexcept
  {
    switch (_keyframes.Property())
    {
      case web::AnimatedProperty::Translate:
      case web::AnimatedProperty::Rotate:
      case web::AnimatedProperty::Scale:
      case web::AnimatedProperty::Transform:
      {
        krys_debug_assert(applicationResults.Transform);
        auto transform = ApplyTransformAnimation(from.Get<web::TransformOperations>(),
                                                 to.Get<web::TransformOperations>(), progress);
        applicationResults.Transform->Multiply(transform);
        return;
      }
      case web::AnimatedProperty::Opacity:
        applicationResults.Opacity = ApplyOpacityAnimation(from.Get<float>(), to.Get<float>(), progress);
        return;
      case web::AnimatedProperty::Filter:
      case web::AnimatedProperty::WebkitBackdropFilter:
        applicationResults.Filters = ApplyFilterAnimation(from.Get<List<krys::FilterFunction>>(),
                                                          to.Get<List<krys::FilterFunction>>(), progress);
        return;
      default: krys_debug_assert(false);
    }
  }

  void TextureMapperAnimations::Add(const TextureMapperAnimation &animation) noexcept
  {
    // Remove the old state if we are resuming a paused animation.
    Remove(animation.Name(), animation.Keyframes().Property());

    _animations.push_back(animation);
  }

  void TextureMapperAnimations::Remove(utf8_stringview name) noexcept
  {
    std::erase_if(_animations, [&](const auto &animation) { return animation.Name() == name; });
  }

  void TextureMapperAnimations::Remove(utf8_stringview name, web::AnimatedProperty property) noexcept
  {
    std::erase_if(_animations, [&](const auto &animation)
                  { return animation.Name() == name && animation.Keyframes().Property() == property; });
  }

  void TextureMapperAnimations::Pause(utf8_stringview name, web::Seconds offset) noexcept
  {
    for (auto &animation : _animations)
    {
      if (animation.Name() == name)
      {
        animation.Pause(offset);
      }
    }
  }

  void TextureMapperAnimations::Suspend(MonotonicTime::duration time) noexcept
  {
    for (auto &animation : _animations)
    {
      animation.Suspend(time);
    }
  }

  void TextureMapperAnimations::Resume(MonotonicTime::duration now) noexcept
  {
    for (auto &animation : _animations)
    {
      animation.Resume(now);
    }
  }

  void TextureMapperAnimations::Apply(TextureMapperAnimation::ApplicationResult &applicationResults,
                                      MonotonicTime::duration time,
                                      TextureMapperAnimation::KeepInternalState keepInternalState) noexcept
  {
    List<TextureMapperAnimation *> translateAnimations;
    List<TextureMapperAnimation *> rotateAnimations;
    List<TextureMapperAnimation *> scaleAnimations;
    List<TextureMapperAnimation *> transformAnimations;
    List<TextureMapperAnimation *> leafAnimations;

    for (auto &animation : _animations)
    {
      switch (animation.Keyframes().Property())
      {
        case web::AnimatedProperty::Translate: translateAnimations.push_back(&animation); break;
        case web::AnimatedProperty::Rotate:    rotateAnimations.push_back(&animation); break;
        case web::AnimatedProperty::Scale:     scaleAnimations.push_back(&animation); break;
        case web::AnimatedProperty::Transform: transformAnimations.push_back(&animation); break;
        default:                               leafAnimations.push_back(&animation);
      }
    }

    if (!translateAnimations.empty() || !rotateAnimations.empty() || !scaleAnimations.empty()
        || !transformAnimations.empty())
    {
      applicationResults.Transform = TransformationMatrix();

      if (translateAnimations.empty())
      {
        applicationResults.Transform->Multiply(_translate);
      }
      else
      {
        for (auto *animation : translateAnimations)
        {
          animation->Apply(applicationResults, time, keepInternalState);
        }
      }

      if (rotateAnimations.empty())
      {
        applicationResults.Transform->Multiply(_rotate);
      }
      else
      {
        for (auto *animation : rotateAnimations)
        {
          animation->Apply(applicationResults, time, keepInternalState);
        }
      }

      if (scaleAnimations.empty())
      {
        applicationResults.Transform->Multiply(_scale);
      }
      else
      {
        for (auto *animation : scaleAnimations)
        {
          animation->Apply(applicationResults, time, keepInternalState);
        }
      }

      if (transformAnimations.empty())
      {
        applicationResults.Transform->Multiply(_transform);
      }
      else
      {
        transformAnimations.back()->Apply(applicationResults, time, keepInternalState);
      }
    }

    for (auto *animation : leafAnimations)
    {
      animation->Apply(applicationResults, time, keepInternalState);
    }
  }

  bool TextureMapperAnimations::HasActiveAnimationsOfType(web::AnimatedProperty type) const noexcept
  {
    return std::ranges::any_of(_animations, [&](const auto &animation)
                               { return animation.Keyframes().Property() == type; });
  }

  bool TextureMapperAnimations::HasRunningAnimations() const noexcept
  {
    return std::ranges::any_of(_animations, [](const auto &animation)
                               { return animation.GetState() == TextureMapperAnimation::State::Playing; });
  }

  bool TextureMapperAnimations::HasRunningTransformAnimations() const noexcept
  {
    return std::ranges::any_of(_animations,
                               [](const auto &animation)
                               {
                                 switch (animation.Keyframes().Property())
                                 {
                                   case web::AnimatedProperty::Translate:
                                   case web::AnimatedProperty::Rotate:
                                   case web::AnimatedProperty::Scale:
                                   case web::AnimatedProperty::Transform: break;
                                   default:                               return false;
                                 }

                                 switch (animation.GetState())
                                 {
                                   case TextureMapperAnimation::State::Playing:
                                   case TextureMapperAnimation::State::Paused:  break;
                                   default:                                     return false;
                                 }

                                 return true;
                               });
  }
}
