#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Animation/Timing/WebAnimationTime.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerAnimation.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerKeyframeValueList.hpp"

namespace krys::boo
{
  /// @brief The values a layer's animations give its properties at a time. A property no animation sets
  /// keeps the layer's own value.
  struct AnimatedValues
  {
    Maybe<TransformationMatrix> Transform;
    Maybe<float> Opacity;
    Maybe<List<krys::FilterFunction>> Filters;
    /// @brief Whether any of the animations sampled is still playing, so the next frame differs.
    bool Playing {false};
  };

  /// @brief An animation of one of a layer's properties, sampled at the time each frame is drawn.
  /// @note Its animation time is worked out from when it last started playing, rather than accumulated
  /// sample by sample.
  class LayerAnimation
  {
  public:
    enum class PlayState : uint8
    {
      Playing,
      Paused,
      Finished,
    };

  private:
    utf8_string _name;
    web::GraphicsLayerKeyframeValueList _keyframes;
    web::GraphicsLayerAnimation _timing;
    /// @brief Its animation time at `_since`, or where it's held while it's paused.
    web::Seconds _time {};
    MonotonicTime::duration _since {};
    PlayState _state {PlayState::Playing};
    /// @brief Whether it's held by a suspension of the layer's animations, rather than paused itself.
    bool _suspended {false};

  public:
    /// @brief An animation that's @p time into its timeline (negative before it starts) at @p now, and
    /// playing.
    LayerAnimation(utf8_stringview name, web::GraphicsLayerKeyframeValueList keyframes,
                   const web::GraphicsLayerAnimation &timing, MonotonicTime::duration now,
                   web::Seconds time) noexcept;

    KRYS_NODISCARD const utf8_string &Name() const noexcept
    {
      return _name;
    }

    KRYS_NODISCARD web::AnimatedProperty Property() const noexcept
    {
      return _keyframes.Property();
    }

    KRYS_NODISCARD PlayState State() const noexcept
    {
      return _state;
    }

    /// @brief Sets its value at @p now in @p values: a transform it multiplies into `values.Transform`, which
    /// must be set; other properties it replaces.
    void Sample(AnimatedValues &values, MonotonicTime::duration now) noexcept;

    /// @brief Holds it @p time into its timeline.
    void Pause(web::Seconds time) noexcept;

    /// @brief Holds it, if it's playing, where it is at @p now, until it's resumed.
    void Suspend(MonotonicTime::duration now) noexcept;

    /// @brief Plays on from where a suspension held it, from @p now. One that's paused itself stays paused.
    void Resume(MonotonicTime::duration now) noexcept;

  private:
    KRYS_NODISCARD web::Seconds TimeAt(MonotonicTime::duration now) const noexcept;

    /// @brief How far through an iteration it is at @p time (in seconds, from its start), from 0 to 1 in the
    /// direction it plays. Past its end, it's held where its last iteration ends.
    KRYS_NODISCARD double DirectedProgress(double time) const noexcept;

    KRYS_NODISCARD bool PlaysBackwards(int64 iteration) const noexcept;

    void SetValue(AnimatedValues &values, const web::GraphicsLayerKeyframe &from,
                  const web::GraphicsLayerKeyframe &to, double progress) const noexcept;
  };

  /// @brief A layer's animations. Its transform is built in the order the transform properties apply:
  /// `translate`, `rotate`, `scale`, then `transform`, each animated or else the layer's own.
  class LayerAnimations
  {
  public:
    /// @brief The layer's own value for each transform property, for those that don't animate.
    struct StaticTransforms
    {
      TransformationMatrix Translate;
      TransformationMatrix Rotate;
      TransformationMatrix Scale;
      TransformationMatrix Transform;
    };

  private:
    List<LayerAnimation> _animations;
    StaticTransforms _staticTransforms;

  public:
    void SetStaticTransforms(StaticTransforms transforms) noexcept
    {
      _staticTransforms = krys::move(transforms);
    }

    /// @brief Adds @p animation, in place of one of the same name and property.
    void Add(LayerAnimation animation) noexcept;

    void Remove(utf8_stringview name) noexcept;

    void Pause(utf8_stringview name, web::Seconds time) noexcept;

    void Suspend(MonotonicTime::duration now) noexcept;

    void Resume(MonotonicTime::duration now) noexcept;

    /// @brief Sets the animations' values at @p now in @p values.
    void Sample(AnimatedValues &values, MonotonicTime::duration now) noexcept;

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return _animations.empty();
    }

    KRYS_NODISCARD bool IsPlaying() const noexcept;
  };
}
