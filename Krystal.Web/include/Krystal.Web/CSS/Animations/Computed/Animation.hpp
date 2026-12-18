/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationComposition.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationDirection.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationFillMode.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationPlayState.hpp"
#include "Krystal.Web/CSS/Animations/Computed/SingleAnimationDelay.hpp"
#include "Krystal.Web/CSS/Animations/Computed/SingleAnimationDuration.hpp"
#include "Krystal.Web/CSS/Animations/Computed/SingleAnimationIterationCount.hpp"
#include "Krystal.Web/CSS/Animations/Computed/SingleAnimationName.hpp"
#include "Krystal.Web/CSS/Animations/Computed/SingleAnimationTimeline.hpp"
#include "Krystal.Web/CSS/Easing/Computed/EasingFunction.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/CSS/Values/Computed/CoordinatedValueListValue.hpp"

namespace krys::web::css::computed
{
  // macro(ownerType, property, type, lowercaseName, uppercaseName)

  // clang-format off
#define KRYS_FOR_EACH_ANIMATION_REFERENCE(macro)                                            \
  macro(css::computed::Animation, AnimationName, css::computed::SingleAnimationName, name, Name)                          \
  macro(css::computed::Animation, AnimationTimeline, css::computed::SingleAnimationTimeline, timeline, Timeline)          \
  macro(css::computed::Animation, AnimationTimingFunction, css::computed::EasingFunction, timingFunction, TimingFunction) \
  macro(css::computed::Animation, AnimationRangeStart, css::computed::SingleAnimationRangeStart, rangeStart, RangeStart)  \
  macro(css::computed::Animation, AnimationRangeEnd, css::computed::SingleAnimationRangeEnd, rangeEnd, RangeEnd)

#define KRYS_FOR_EACH_ANIMATION_VALUE(macro)                                       \
  macro(css::computed::Animation, AnimationDelay, css::computed::SingleAnimationDelay, delay, Delay)             \
  macro(css::computed::Animation, AnimationDuration, css::computed::SingleAnimationDuration, duration, Duration) \
  macro(css::computed::Animation, AnimationIterationCount, css::computed::SingleAnimationIterationCount, iterationCount, IterationCount)

#define KRYS_FOR_EACH_ANIMATION_ENUM(macro)                                      \
  macro(css::computed::Animation, AnimationDirection, css::computed::AnimationDirection, direction, Direction) \
  macro(css::computed::Animation, AnimationFillMode, css::computed::AnimationFillMode, fillMode, FillMode)     \
  macro(css::computed::Animation, AnimationPlayState, css::computed::AnimationPlayState, playState, PlayState) \
  macro(css::computed::Animation, AnimationComposition, css::computed::AnimationComposition, composition, Composition)

#define KRYS_FOR_EACH_ANIMATION_SHORTHAND(macro) \
  macro(css::computed::Animation, AnimationRange, css::computed::SingleAnimationRange, range, Range)

#define KRYS_FOR_EACH_ANIMATION_PROPERTY(macro) \
  KRYS_FOR_EACH_ANIMATION_REFERENCE(macro)      \
  KRYS_FOR_EACH_ANIMATION_VALUE(macro)          \
  KRYS_FOR_EACH_ANIMATION_ENUM(macro)
  // clang-format on

  /// @brief One animation of an element's `animation-*` coordinated value list.
  struct Animation
  {
  private:
    struct AnimationData : RefCounted<AnimationData>
    {
      SingleAnimationName _name;
      SingleAnimationDelay _delay;
      SingleAnimationDuration _duration;
      SingleAnimationIterationCount _iterationCount;
      SingleAnimationTimeline _timeline;
      computed::EasingFunction _timingFunction;
      Maybe<computed::EasingFunction> _defaultTimingFunctionForKeyframes;
      SingleAnimationRangeStart _rangeStart;
      SingleAnimationRangeEnd _rangeEnd;
      uint8 _direction : 2;
      uint8 _fillMode : 2;
      uint8 _playState : 2;
      uint8 _composition : 2;

      KRYS_FOR_EACH_ANIMATION_PROPERTY(KRYS_DECLARE_COORDINATED_VALUE_LIST_IS_SET_AND_IS_FILLED_MEMBERS)

      KRYS_NODISCARD static Ref<AnimationData> Create() noexcept
      {
        return AdoptRef(*new AnimationData());
      }

      KRYS_NODISCARD static Ref<AnimationData> Create(const AnimationData &other) noexcept
      {
        return AdoptRef(*new AnimationData(other));
      }

      AnimationData() noexcept;

      AnimationData(const AnimationData &) noexcept;

      KRYS_NODISCARD bool operator==(const AnimationData &) const noexcept;
    };

    Ref<AnimationData> _data;

  public:
    Animation() noexcept;

    Animation(SingleAnimationName &&) noexcept;

    KRYS_NODISCARD const SingleAnimationName &GetName() const noexcept
    {
      return _data->_name;
    }

    KRYS_NODISCARD SingleAnimationDelay GetDelay() const noexcept
    {
      return _data->_delay;
    }

    KRYS_NODISCARD AnimationDirection GetDirection() const noexcept
    {
      return static_cast<AnimationDirection>(_data->_direction);
    }

    KRYS_NODISCARD SingleAnimationDuration GetDuration() const noexcept
    {
      return _data->_duration;
    }

    KRYS_NODISCARD AnimationFillMode GetFillMode() const noexcept
    {
      return static_cast<AnimationFillMode>(_data->_fillMode);
    }

    KRYS_NODISCARD SingleAnimationIterationCount GetIterationCount() const noexcept
    {
      return _data->_iterationCount;
    }

    KRYS_NODISCARD AnimationPlayState GetPlayState() const noexcept
    {
      return static_cast<AnimationPlayState>(_data->_playState);
    }

    KRYS_NODISCARD const SingleAnimationTimeline &GetTimeline() const noexcept
    {
      return _data->_timeline;
    }

    KRYS_NODISCARD const computed::EasingFunction &GetTimingFunction() const noexcept
    {
      return _data->_timingFunction;
    }

    KRYS_NODISCARD AnimationComposition GetComposition() const noexcept
    {
      return static_cast<AnimationComposition>(_data->_composition);
    }

    KRYS_NODISCARD const SingleAnimationRangeStart &GetRangeStart() const noexcept
    {
      return _data->_rangeStart;
    }

    KRYS_NODISCARD const SingleAnimationRangeEnd &GetRangeEnd() const noexcept
    {
      return _data->_rangeEnd;
    }

    KRYS_NODISCARD static SingleAnimationName InitialName() noexcept
    {
      return keywords::None {};
    }

    KRYS_NODISCARD static SingleAnimationDelay InitialDelay() noexcept
    {
      return SingleAnimationDelay {0};
    }

    KRYS_NODISCARD static AnimationDirection InitialDirection() noexcept
    {
      return AnimationDirection::Normal;
    }

    KRYS_NODISCARD static SingleAnimationDuration InitialDuration() noexcept
    {
      return keywords::Auto {};
    }

    KRYS_NODISCARD static AnimationFillMode InitialFillMode() noexcept
    {
      return AnimationFillMode::None;
    }

    KRYS_NODISCARD static SingleAnimationIterationCount InitialIterationCount() noexcept
    {
      return 1.0;
    }

    KRYS_NODISCARD static AnimationPlayState InitialPlayState() noexcept
    {
      return AnimationPlayState::Running;
    }

    KRYS_NODISCARD static AnimationComposition InitialComposition() noexcept
    {
      return AnimationComposition::Replace;
    }

    KRYS_NODISCARD static SingleAnimationTimeline InitialTimeline() noexcept
    {
      return keywords::Auto {};
    }

    KRYS_NODISCARD static computed::EasingFunction InitialTimingFunction() noexcept
    {
      return computed::EasingFunction::FromKeyword(computed::CubicBezierKeyword::Ease);
    }

    KRYS_NODISCARD static SingleAnimationRangeStart InitialRangeStart() noexcept
    {
      return keywords::Normal {};
    }

    KRYS_NODISCARD static SingleAnimationRangeEnd InitialRangeEnd() noexcept
    {
      return keywords::Normal {};
    }

    KRYS_NODISCARD const Maybe<computed::EasingFunction> &DefaultTimingFunctionForKeyframes() const noexcept
    {
      return _data->_defaultTimingFunctionForKeyframes;
    }

    void SetDefaultTimingFunctionForKeyframes(Maybe<computed::EasingFunction> function) noexcept
    {
      _data->_defaultTimingFunctionForKeyframes = krys::move(function);
    }

    KRYS_FOR_EACH_ANIMATION_REFERENCE(KRYS_DECLARE_COORDINATED_VALUE_LIST_GETTER_AND_SETTERS_REFERENCE)
    KRYS_FOR_EACH_ANIMATION_VALUE(KRYS_DECLARE_COORDINATED_VALUE_LIST_GETTER_AND_SETTERS_VALUE)
    KRYS_FOR_EACH_ANIMATION_ENUM(KRYS_DECLARE_COORDINATED_VALUE_LIST_GETTER_AND_SETTERS_ENUM)

    // Support for the `animation-range` shorthand.
    KRYS_NODISCARD static SingleAnimationRange InitialRange() noexcept
    {
      return {InitialRangeStart(), InitialRangeEnd()};
    }

    KRYS_NODISCARD SingleAnimationRange GetRange() const noexcept
    {
      return {GetRangeStart(), GetRangeEnd()};
    }

    void SetRange(SingleAnimationRange range) noexcept
    {
      SetRangeStart(krys::move(range.Start));
      SetRangeEnd(krys::move(range.End));
    }

    void FillRange(SingleAnimationRange &&range) noexcept
    {
      FillRangeStart(krys::move(range.Start));
      FillRangeEnd(krys::move(range.End));
    }

    void ClearRange() noexcept
    {
      ClearRangeStart();
      ClearRangeEnd();
    }

    KRYS_NODISCARD bool IsRangeUnset() const noexcept
    {
      return IsRangeStartUnset() && IsRangeEndUnset();
    }

    KRYS_NODISCARD bool IsRangeSet() const noexcept
    {
      return IsRangeStartSet() || IsRangeEndSet();
    }

    KRYS_NODISCARD bool IsRangeFilled() const noexcept
    {
      return IsRangeStartFilled() || IsRangeEndFilled();
    }

    /// @brief Used for animation composite order sorting needed when backing a `css::CSSAnimation` object.
    /// @see https://drafts.csswg.org/css-animations-2/#animation-composite-order
    KRYS_NODISCARD uint64 SortingIdentity() const noexcept
    {
      return reinterpret_cast<uint64>(_data.get());
    }

    KRYS_NODISCARD bool operator==(const Animation &other) const noexcept
    {
      return _data.get() == other._data.get() || *_data == *other._data;
    }

    // CoordinatedValueList interface.

    constexpr static auto ComputedValueUsesUsedValues = false;
    constexpr static auto BaseProperty = PropertyNameConstant<PropertyId::AnimationName> {};
    constexpr static auto Properties =
      Tuple {KRYS_FOR_EACH_ANIMATION_PROPERTY(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY)};

    KRYS_NODISCARD static Animation Clone(const Animation &other) noexcept
    {
      return Animation {AnimationData::Create(*other._data)};
    }

    KRYS_NODISCARD bool IsInitial() const noexcept
    {
      return _data->_name.IsNone();
    }

  private:
    // Needed by macros to access members.
    KRYS_NODISCARD AnimationData &Data() noexcept
    {
      return *_data;
    }

    KRYS_NODISCARD const AnimationData &Data() const noexcept
    {
      return *_data;
    }

    explicit Animation(Ref<AnimationData> &&data) noexcept : _data {krys::move(data)}
    {
    }
  };
}

namespace krys::web::css
{
  KRYS_FOR_EACH_ANIMATION_REFERENCE(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_REFERENCE)
  KRYS_FOR_EACH_ANIMATION_VALUE(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_VALUE)
  KRYS_FOR_EACH_ANIMATION_ENUM(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_ENUM)
  KRYS_FOR_EACH_ANIMATION_SHORTHAND(KRYS_DECLARE_COORDINATED_VALUE_LIST_PROPERTY_ACCESSOR_SHORTHAND)
}

#undef KRYS_FOR_EACH_ANIMATION_REFERENCE
#undef KRYS_FOR_EACH_ANIMATION_VALUE
#undef KRYS_FOR_EACH_ANIMATION_ENUM
#undef KRYS_FOR_EACH_ANIMATION_SHORTHAND
#undef KRYS_FOR_EACH_ANIMATION_PROPERTY
