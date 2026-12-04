#include "Krystal.Booey/Compositing/LayerAnimation.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"
#include <algorithm>
#include <cmath>

namespace krys::boo
{
  namespace
  {
    KRYS_NODISCARD bool IsTransformProperty(web::AnimatedProperty property) noexcept
    {
      switch (property)
      {
        case web::AnimatedProperty::Translate:
        case web::AnimatedProperty::Rotate:
        case web::AnimatedProperty::Scale:
        case web::AnimatedProperty::Transform: return true;
        default:                               return false;
      }
    }

    KRYS_NODISCARD TransformationMatrix BlendedTransform(const web::TransformOperations &from,
                                                         const web::TransformOperations &to,
                                                         double progress) noexcept
    {
      // The ends are the keyframes' own values, exactly.
      TransformationMatrix matrix;
      if (progress == 0)
      {
        from.Apply(matrix);
      }
      else if (progress == 1)
      {
        to.Apply(matrix);
      }
      else
      {
        web::Blend(from, to, web::BlendingContext(progress)).Apply(matrix);
      }
      return matrix;
    }

    KRYS_NODISCARD float BlendedOpacity(float from, float to, double progress) noexcept
    {
      if (progress == 0)
      {
        return from;
      }
      if (progress == 1)
      {
        return to;
      }
      return static_cast<float>(from + progress * (to - from));
    }

    /// @brief Filter lists blend function by function, a function missing from one list blending with its
    /// identity. Lists whose functions differ in kind don't blend: they switch at the end.
    KRYS_NODISCARD List<krys::FilterFunction> BlendedFilters(Span<const krys::FilterFunction> from,
                                                             Span<const krys::FilterFunction> to,
                                                             double progress) noexcept
    {
      if (progress == 0)
      {
        return {from.begin(), from.end()};
      }
      const bool kindsDiffer = !from.empty() && !to.empty() && !web::FunctionKindsMatch(from, to);
      if (progress == 1 || kindsDiffer)
      {
        return {to.begin(), to.end()};
      }

      List<krys::FilterFunction> blended;
      const size_t count = std::max(from.size(), to.size());
      blended.reserve(count);
      for (size_t i = 0; i < count; ++i)
      {
        blended.push_back(web::Blend(i < from.size() ? &from[i] : nullptr, i < to.size() ? &to[i] : nullptr,
                                     web::BlendingContext(progress)));
      }
      return blended;
    }
  }

  LayerAnimation::LayerAnimation(utf8_stringview name, web::GraphicsLayerKeyframeValueList keyframes,
                                 const web::GraphicsLayerAnimation &timing, MonotonicTime::duration now,
                                 web::Seconds time) noexcept
      : _name(name), _keyframes(krys::move(keyframes)), _timing(timing), _time(time), _since(now)
  {
  }

  web::Seconds LayerAnimation::TimeAt(MonotonicTime::duration now) const noexcept
  {
    if (_state != PlayState::Playing)
    {
      return _time;
    }
    // Animation time passes at the playback rate, backwards for a negative one.
    return _time + web::Seconds(now - _since) * _timing.PlaybackRate;
  }

  bool LayerAnimation::PlaysBackwards(int64 iteration) const noexcept
  {
    const bool odd = iteration % 2 != 0;
    switch (_timing.Direction)
    {
      case web::PlaybackDirection::Reverse:          return true;
      case web::PlaybackDirection::Alternate:        return odd;
      case web::PlaybackDirection::AlternateReverse: return !odd;
      default:                                       return false;
    }
  }

  double LayerAnimation::DirectedProgress(double time) const noexcept
  {
    const double duration = _timing.IterationDuration;
    const double iterations = _timing.Iterations;

    // Past the end (never, for an infinite count), it's held where its last iteration ends: partway
    // through it for a fractional count.
    // @see https://drafts.csswg.org/web-animations-1/#calculating-the-simple-iteration-progress
    if (time >= duration * iterations)
    {
      double whole = 0;
      const double fraction = std::modf(iterations, &whole);
      const bool endsPartway = fraction != 0 || iterations == 0;
      const auto lastIteration = static_cast<int64>(endsPartway ? whole : whole - 1);
      const double progress = endsPartway ? fraction : 1;
      return PlaysBackwards(lastIteration) ? 1 - progress : progress;
    }
    if (duration == 0)
    {
      return 0;
    }

    // Played backwards, it can pass its start before the main thread stops it: it holds its start.
    const double iterationTime = std::max(0.0, time) / duration;
    const auto iteration = static_cast<int64>(iterationTime);
    const double progress = iterationTime - static_cast<double>(iteration);
    return PlaysBackwards(iteration) ? 1 - progress : progress;
  }

  void LayerAnimation::Sample(AnimatedValues &values, MonotonicTime::duration now) noexcept
  {
    const double time = TimeAt(now).count();
    if (time >= _timing.IterationDuration * _timing.Iterations)
    {
      _state = PlayState::Finished;
    }
    values.Playing |= _state == PlayState::Playing;

    // The effect's easing applies to the iteration's progress, and then the easing of the interval it falls
    // in between keyframes. An easing that overshoots extrapolates the first or last interval.
    // @see https://drafts.csswg.org/web-animations-1/#calculating-the-transformed-progress
    // @see https://drafts.csswg.org/web-animations-1/#the-effect-value-of-a-keyframe-animation-effect
    const double progress =
      _timing.Easing.TransformProgress(DirectedProgress(time), _timing.IterationDuration);
    size_t interval = 0;
    while (interval + 2 < _keyframes.Size() && progress >= _keyframes.At(interval + 1).KeyTime)
    {
      ++interval;
    }
    const auto &from = _keyframes.At(interval);
    const auto &to = _keyframes.At(interval + 1);

    const double length = to.KeyTime - from.KeyTime;
    double intervalProgress = length != 0 ? (progress - from.KeyTime) / length : 1;
    if (const auto &easing = from.Easing ? from.Easing : _timing.KeyframeEasing)
    {
      intervalProgress = easing->TransformProgress(intervalProgress, _timing.IterationDuration);
    }
    SetValue(values, from, to, intervalProgress);
  }

  void LayerAnimation::SetValue(AnimatedValues &values, const web::GraphicsLayerKeyframe &from,
                                const web::GraphicsLayerKeyframe &to, double progress) const noexcept
  {
    const auto property = _keyframes.Property();
    if (IsTransformProperty(property))
    {
      krys_debug_assert(values.Transform);
      values.Transform->Multiply(
        BlendedTransform(from.Get<web::TransformOperations>(), to.Get<web::TransformOperations>(), progress));
      return;
    }

    switch (property)
    {
      case web::AnimatedProperty::Opacity:
        values.Opacity = BlendedOpacity(from.Get<float>(), to.Get<float>(), progress);
        return;
      case web::AnimatedProperty::Filter:
      case web::AnimatedProperty::BackdropFilter:
        values.Filters = BlendedFilters(from.Get<List<krys::FilterFunction>>(),
                                        to.Get<List<krys::FilterFunction>>(), progress);
        return;
      default: krys_debug_assert(false);
    }
  }

  void LayerAnimation::Pause(web::Seconds time) noexcept
  {
    _time = time;
    _state = PlayState::Paused;
    _suspended = false;
  }

  void LayerAnimation::Suspend(MonotonicTime::duration now) noexcept
  {
    if (_state != PlayState::Playing)
    {
      return;
    }
    _time = TimeAt(now);
    _state = PlayState::Paused;
    _suspended = true;
  }

  void LayerAnimation::Resume(MonotonicTime::duration now) noexcept
  {
    if (!_suspended)
    {
      return;
    }
    _since = now;
    _state = PlayState::Playing;
    _suspended = false;
  }

  void LayerAnimations::Add(LayerAnimation animation) noexcept
  {
    std::erase_if(
      _animations, [&](const LayerAnimation &existing)
      { return existing.Name() == animation.Name() && existing.Property() == animation.Property(); });
    _animations.push_back(krys::move(animation));
  }

  void LayerAnimations::Remove(utf8_stringview name) noexcept
  {
    std::erase_if(_animations, [&](const LayerAnimation &animation) { return animation.Name() == name; });
  }

  void LayerAnimations::Pause(utf8_stringview name, web::Seconds time) noexcept
  {
    for (auto &animation : _animations)
    {
      if (animation.Name() == name)
      {
        animation.Pause(time);
      }
    }
  }

  void LayerAnimations::Suspend(MonotonicTime::duration now) noexcept
  {
    for (auto &animation : _animations)
    {
      animation.Suspend(now);
    }
  }

  void LayerAnimations::Resume(MonotonicTime::duration now) noexcept
  {
    for (auto &animation : _animations)
    {
      animation.Resume(now);
    }
  }

  void LayerAnimations::Sample(AnimatedValues &values, MonotonicTime::duration now) noexcept
  {
    const bool animatesTransform = std::ranges::any_of(_animations, [](const LayerAnimation &animation)
                                                       { return IsTransformProperty(animation.Property()); });
    if (animatesTransform)
    {
      // Every animation of an individual transform property applies; of `transform`, only the last.
      values.Transform = TransformationMatrix();
      const Pair<web::AnimatedProperty, const TransformationMatrix *> parts[] {
        {web::AnimatedProperty::Translate, &_staticTransforms.Translate},
        {web::AnimatedProperty::Rotate, &_staticTransforms.Rotate},
        {web::AnimatedProperty::Scale, &_staticTransforms.Scale},
      };
      for (const auto &[property, staticTransform] : parts)
      {
        bool animated = false;
        for (auto &animation : _animations)
        {
          if (animation.Property() == property)
          {
            animation.Sample(values, now);
            animated = true;
          }
        }
        if (!animated)
        {
          values.Transform->Multiply(*staticTransform);
        }
      }

      auto last =
        std::ranges::find_if(_animations.rbegin(), _animations.rend(), [](const LayerAnimation &animation)
                             { return animation.Property() == web::AnimatedProperty::Transform; });
      if (last != _animations.rend())
      {
        last->Sample(values, now);
      }
      else
      {
        values.Transform->Multiply(_staticTransforms.Transform);
      }
    }

    for (auto &animation : _animations)
    {
      if (!IsTransformProperty(animation.Property()))
      {
        animation.Sample(values, now);
      }
    }
  }

  bool LayerAnimations::IsPlaying() const noexcept
  {
    return std::ranges::any_of(_animations, [](const LayerAnimation &animation)
                               { return animation.State() == LayerAnimation::PlayState::Playing; });
  }
}
