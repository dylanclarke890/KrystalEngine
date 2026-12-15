#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys
{
  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T LinearInterpolation(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return value;
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuadraticEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return value * value;
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuadraticEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return -(value * (value - T(2)));
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuadraticEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(0.5))
    {
      return T(2) * value * value;
    }
    else
    {
      return (-T(2) * value * value) + (4 * value) - One<T>();
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T CubicEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return value * value * value;
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T CubicEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    const T f = value - One<T>();
    return f * f * f + One<T>();
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T CubicEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(0.5))
    {
      return T(4) * value * value * value;
    }
    else
    {
      const T f = ((T(2) * value) - T(2));
      return T(0.5) * f * f * f + One<T>();
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuarticEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return value * value * value * value;
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuarticEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    const T f = (value - One<T>());
    return f * f * f * (One<T>() - value) + One<T>();
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuarticEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(0.5))
    {
      return T(8) * value * value * value * value;
    }
    else
    {
      const T f = (value - One<T>());
      return -T(8) * f * f * f * f + One<T>();
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuinticEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return value * value * value * value * value;
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuinticEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    const T f = (value - One<T>());
    return f * f * f * f * f + One<T>();
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T QuinticEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(0.5))
    {
      return T(16) * value * value * value * value * value;
    }
    else
    {
      const T f = ((T(2) * value) - T(2));
      return T(0.5) * f * f * f * f * f + One<T>();
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T SineEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return Sin((value - One<T>()) * HalfPi<T>()) + One<T>();
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T SineEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return Sin(value * HalfPi<T>());
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T SineEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return T(0.5) * (One<T>() - Cos(value * Pi<T>()));
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T CircularEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return One<T>() - Sqrt(One<T>() - (value * value));
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T CircularEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return Sqrt((T(2) - value) * value);
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T CircularEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(0.5))
    {
      return T(0.5) * (One<T>() - Sqrt(One<T>() - T(4) * (value * value)));
    }
    else
    {
      return T(0.5) * (Sqrt(-((T(2) * value) - T(3)) * ((T(2) * value) - One<T>())) + One<T>());
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T ExponentialEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value <= Zero<T>())
    {
      return value;
    }
    else
    {
      const T complementary = value - One<T>();
      const T two = T(2);
      return Pow(two, complementary * T(10));
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T ExponentialEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value >= One<T>())
    {
      return value;
    }
    else
    {
      return One<T>() - Pow(T(2), -T(10) * value);
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T ExponentialEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(0.5))
    {
      return T(0.5) * Pow(T(2), (T(20) * value) - T(10));
    }
    else
    {
      return -T(0.5) * Pow(T(2), (-T(20) * value) + T(10)) + One<T>();
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T ElasticEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return Sin(T(13) * HalfPi<T>() * value) * Pow(T(2), T(10) * (value - One<T>()));
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T ElasticEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return Sin(-T(13) * HalfPi<T>() * (value + One<T>())) * Pow(T(2), -T(10) * value) + One<T>();
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T ElasticEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(0.5))
    {
      return T(0.5) * Sin(T(13) * HalfPi<T>() * (T(2) * value))
             * Pow(T(2), T(10) * ((T(2) * value) - One<T>()));
    }
    else
    {
      return T(0.5)
             * (Sin(-T(13) * HalfPi<T>() * ((T(2) * value - One<T>()) + One<T>()))
                  * Pow(T(2), -T(10) * (T(2) * value - One<T>()))
                + T(2));
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BackEaseIn(const T value, const T o) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    T z = ((o + One<T>()) * value) - o;
    return (value * value * z);
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BackEaseOut(const T value, const T o) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    T n = value - One<T>();
    T z = ((o + One<T>()) * n) + o;
    return (n * n * z) + One<T>();
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BackEaseInOut(const T value, const T o) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    T s = o * T(1.525);
    T x = T(0.5);
    T n = value / T(0.5);

    if (n < T(1))
    {
      T z = ((s + T(1)) * n) - s;
      T m = n * n * z;
      return x * m;
    }
    else
    {
      n -= T(2);
      T z = ((s + T(1)) * n) + s;
      T m = (n * n * z) + T(2);
      return x * m;
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BackEaseIn(const T value) noexcept
  {
    return BackEaseIn(value, T(1.70158));
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BackEaseOut(const T value) noexcept
  {
    return BackEaseOut(value, T(1.70158));
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BackEaseInOut(const T value) noexcept
  {
    return BackEaseInOut(value, T(1.70158));
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BounceEaseOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(4.0 / 11.0))
    {
      return (T(121) * value * value) / T(16);
    }
    else if (value < T(8.0 / 11.0))
    {
      return (T(363.0 / 40.0) * value * value) - (T(99.0 / 10.0) * value) + T(17.0 / 5.0);
    }
    else if (value < T(9.0 / 10.0))
    {
      return (T(4356.0 / 361.0) * value * value) - (T(35442.0 / 1805.0) * value) + T(16061.0 / 1805.0);
    }
    else
    {
      return (T(54.0 / 5.0) * value * value) - (T(513.0 / 25.0) * value) + T(268.0 / 25.0);
    }
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BounceEaseIn(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");
    return One<T>() - BounceEaseOut(One<T>() - value);
  }

  template <FloatingPoint T>
  KRYS_NODISCARD constexpr T BounceEaseInOut(const T value) noexcept
  {
    krys_debug_assert_msg(value >= Zero<T>() && value <= One<T>(), "Value out of bounds [0,1]");

    if (value < T(0.5))
    {
      return T(0.5) * (One<T>() - BounceEaseOut(One<T>() - value * T(2)));
    }
    else
    {
      return T(0.5) * BounceEaseOut(value * T(2) - One<T>()) + T(0.5);
    }
  }

  /// @brief Where a step easing's jumps fall (CSS Easing's `<step-position>`). `Start` and `End` are
  /// `JumpStart` and `JumpEnd` under their older names.
  enum class StepPosition : uint8
  {
    JumpStart,
    JumpEnd,
    JumpNone,
    JumpBoth,
    Start,
    End,
  };

  /// @brief Eases @p progress into @p steps equal steps, jumping at @p position (CSS Easing's `steps()`).
  /// @param before Whether @p progress is from before the animation starts, when a jump exactly on a step
  /// boundary isn't taken yet.
  KRYS_NODISCARD double StepEasing(double progress, int32 steps, StepPosition position,
                                   bool before = false) noexcept;

  /// @brief A point on a piecewise-linear easing curve: the output @p Value at input @p Progress.
  struct LinearEasingPoint
  {
    double Value;
    double Progress;

    KRYS_NODISCARD bool operator==(const LinearEasingPoint &) const noexcept = default;
  };

  /// @brief Eases @p progress along the piecewise-linear curve through @p points, ordered by progress
  /// (CSS Easing's `linear()`), extending its first and last segments beyond them. One point is its value
  /// throughout, and none the identity.
  KRYS_NODISCARD double LinearEasing(Span<const LinearEasingPoint> points, double progress) noexcept;
}
