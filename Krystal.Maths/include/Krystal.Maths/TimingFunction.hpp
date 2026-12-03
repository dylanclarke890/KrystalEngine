#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Easing.hpp"

namespace krys
{
  /// @brief Eases along a cubic Bézier curve from (0, 0) to (1, 1) with control points (`X1`, `Y1`) and
  /// (`X2`, `Y2`), where x is the input progress and y the output (CSS Easing's `cubic-bezier()`).
  struct CubicBezierTimingFunction
  {
    double X1 {0};
    double Y1 {0};
    double X2 {1};
    double Y2 {1};

    /// @brief Starts quickly and slows to the end.
    KRYS_NODISCARD constexpr static CubicBezierTimingFunction Ease() noexcept
    {
      return {0.25, 0.1, 0.25, 1};
    }

    /// @brief Starts slowly and speeds up.
    KRYS_NODISCARD constexpr static CubicBezierTimingFunction EaseIn() noexcept
    {
      return {0.42, 0, 1, 1};
    }

    /// @brief Starts quickly and slows down.
    KRYS_NODISCARD constexpr static CubicBezierTimingFunction EaseOut() noexcept
    {
      return {0, 0, 0.58, 1};
    }

    /// @brief Starts and ends slowly.
    KRYS_NODISCARD constexpr static CubicBezierTimingFunction EaseInOut() noexcept
    {
      return {0.42, 0, 0.58, 1};
    }

    /// @brief Whether the curve is the identity: both control points lie on the line y = x.
    KRYS_NODISCARD constexpr bool IsLinear() const noexcept
    {
      return X1 == Y1 && X2 == Y2;
    }

    KRYS_NODISCARD constexpr bool operator==(const CubicBezierTimingFunction &) const noexcept = default;
  };

  /// @brief Eases in `Steps` equal jumps, which fall where `Position` says (CSS Easing's `steps()`).
  struct StepsTimingFunction
  {
    int32 Steps {1};
    StepPosition Position {StepPosition::End};

    KRYS_NODISCARD constexpr bool operator==(const StepsTimingFunction &) const noexcept = default;
  };

  /// @brief Eases as a damped spring released from 0 towards 1 settles, over the animation's duration in
  /// seconds.
  struct SpringTimingFunction
  {
    double Mass {1};
    double Stiffness {100};
    double Damping {10};
    double InitialVelocity {0};

    KRYS_NODISCARD constexpr bool operator==(const SpringTimingFunction &) const noexcept = default;
  };

  /// @brief Eases along the piecewise-linear curve through `Points`, ordered by progress (CSS Easing's
  /// `linear()`); without points, the identity.
  struct LinearTimingFunction
  {
    List<LinearEasingPoint> Points;

    KRYS_NODISCARD bool operator==(const LinearTimingFunction &) const noexcept = default;
  };

  /// @brief Maps an animation's input progress to its output progress: one of the easing curves above, the
  /// identity by default.
  /// @note A value: copies are independent, so one can be handed to another thread as it is.
  class TimingFunction
  {
  public:
    using FunctionVariant =
      Variant<LinearTimingFunction, CubicBezierTimingFunction, StepsTimingFunction, SpringTimingFunction>;

    /// @brief Whether the progress is from before the animation starts (CSS Easing's before flag).
    enum class Before : bool
    {
      No,
      Yes,
    };

  private:
    FunctionVariant _function;

  public:
    TimingFunction() noexcept = default;

    TimingFunction(LinearTimingFunction function) noexcept : _function(krys::move(function))
    {
    }

    constexpr TimingFunction(CubicBezierTimingFunction function) noexcept : _function(function)
    {
    }

    constexpr TimingFunction(StepsTimingFunction function) noexcept : _function(function)
    {
    }

    constexpr TimingFunction(SpringTimingFunction function) noexcept : _function(function)
    {
    }

    KRYS_NODISCARD const FunctionVariant &Function() const noexcept
    {
      return _function;
    }

    template <typename T>
    KRYS_NODISCARD bool Is() const noexcept
    {
      return std::holds_alternative<T>(_function);
    }

    /// @brief The function as a @p T; null if it's another kind.
    template <typename T>
    KRYS_NODISCARD const T *TryGet() const noexcept
    {
      return std::get_if<T>(&_function);
    }

    /// @brief The output progress for @p progress, in an animation @p duration seconds long (which a spring
    /// runs over, and which sets how precisely a Bézier curve is solved).
    KRYS_NODISCARD double TransformProgress(double progress, double duration,
                                            Before before = Before::No) const noexcept;

    KRYS_NODISCARD bool operator==(const TimingFunction &) const noexcept = default;
  };
}
