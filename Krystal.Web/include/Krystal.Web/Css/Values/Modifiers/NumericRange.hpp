/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Extras.hpp"
#include <algorithm>

namespace krys::web::css
{
  /// @brief Options to indicate how the range should be interpreted.
  enum class NumericRangeClampOptions : uint8
  {
    /// @brief Indicates that at parse time, out of range values invalidate the parse.
    /// Out of range values at style building always clamp.
    Default,

    /// @brief Indicates that at parse time, an out of range lower value should clamp
    /// instead of invalidating the parse. An out of range upper value will still invalidate
    /// the parse. Out of range values at style building always clamp.
    ClampLower,

    /// @brief Indicates that at parse time, an out of range upper value should clamp
    /// instead of invalidating the parse. An out of range lower value will still invalidate
    /// the parse. Out of range values at style building always clamp.
    ClampUpper,

    /// @brief Indicates that at parse time, an out of range lower or upper value should
    /// clamp instead of invalidating the parse. Out of range values at style building
    /// always clamp.
    ClampBoth,
  };

  // Options to indicate how the primitive should consider its value with regards to zoom.
  // NOTE: This option is only meaningful for Style::Length`.
  // FIXME: These options are temporary while `zoom` is moving from style building time to use time.
  enum class NumericRangeZoomOptions : bool
  {
    // `Default` indicates the value held in the primitive has had zoom applied to it.
    Default,

    // `Unzoomed` indicates the value held in the primitive has NOT had zoom applied to it.
    Unzoomed,
  };

  /// @brief Representation for `CSS bracketed range notation`. Represents a closed range between (and
  /// including) `min` and `max`.
  /// @see https://drafts.csswg.org/css-values-4/#numeric-ranges
  struct NumericRange
  {
    constexpr static double Inf = std::numeric_limits<double>::infinity();

    double Min {-Inf};
    double Max {Inf};
    NumericRangeClampOptions ClampOptions {NumericRangeClampOptions::Default};
    NumericRangeZoomOptions ZoomOptions {NumericRangeZoomOptions::Default};

    constexpr NumericRange(double min, double max,
                           NumericRangeClampOptions clampOptions = NumericRangeClampOptions::Default,
                           NumericRangeZoomOptions zoomOptions = NumericRangeZoomOptions::Default) noexcept
        : Min(min), Max(max), ClampOptions(clampOptions), ZoomOptions(zoomOptions)
    {
    }

    constexpr bool operator==(const NumericRange &) const noexcept = default;
  };

  /// @brief Constant value for `[−∞,∞]`.
  constexpr auto All = NumericRange {-NumericRange::Inf, NumericRange::Inf};
  constexpr auto AllUnzoomed =
    NumericRange {-NumericRange::Inf, NumericRange::Inf, NumericRangeClampOptions::Default,
                  NumericRangeZoomOptions::Unzoomed};

  /// @brief Constant value for `[0,∞]`.
  constexpr auto NonNegative = NumericRange {0, NumericRange::Inf};
  constexpr auto NonNegativeUnzoomed =
    NumericRange {0, NumericRange::Inf, NumericRangeClampOptions::Default, NumericRangeZoomOptions::Unzoomed};

  /// @brief Constant value for `[1,∞]`.
  constexpr auto Positive = NumericRange {1, NumericRange::Inf};

  /// @brief Constant value for `[0,1]`.
  constexpr auto ClosedUnitRange = NumericRange {0, 1};

  /// @brief Constant value for `[0,1(clamp upper)]`.
  constexpr auto ClosedUnitRangeClampUpper = NumericRange {0, 1, NumericRangeClampOptions::ClampUpper};

  /// @brief Constant value for `[0,1(clamp both)]`.
  constexpr auto ClosedUnitRangeClampBoth = NumericRange {0, 1, NumericRangeClampOptions::ClampBoth};

  /// @brief Constant value for `[0,100]`.
  constexpr auto ClosedPercentageRange = NumericRange {0, 100};

  /// @brief Constant value for `[0,100(clamp upper)]`.
  constexpr auto ClosedPercentageRangeClampUpper =
    NumericRange {0, 100, NumericRangeClampOptions::ClampUpper};

  /// @brief Clamps a floating point value to within `range`.
  template <NumericRange range, FloatingPoint T, typename U>
  KRYS_NODISCARD constexpr T ClampToRange(U value) noexcept
  {
    return ClampTo<T>(value, std::max<T>(static_cast<T>(range.Min), -std::numeric_limits<T>::max()),
                      std::min<T>(static_cast<T>(range.Max), std::numeric_limits<T>::max()));
  }

  /// @brief Clamps a floating point value to within `range` and within additional provided range.
  template <NumericRange range, FloatingPoint T, typename U>
  KRYS_NODISCARD constexpr T ClampToRange(U value, T additionalMinimum, T additionalMaximum) noexcept
  {
    return ClampTo<T>(
      value,
      std::max<T>(std::max<T>(static_cast<T>(range.Min), -std::numeric_limits<T>::max()), additionalMinimum),
      std::min<T>(std::min<T>(static_cast<T>(range.Max), std::numeric_limits<T>::max()), additionalMaximum));
  }

  /// @brief Clamps an unsigned integral value to within `range`.
  template <NumericRange range, UnsignedIntegral T, typename U>
  KRYS_NODISCARD constexpr T ClampToRange(U value) noexcept
  {
    static_assert(range.Min >= 0);

    if constexpr (range.Max == NumericRange::Inf)
    {
      return ClampTo<T>(value, static_cast<T>(range.Min), std::numeric_limits<T>::max());
    }
    else
    {
      return ClampTo<T>(value, static_cast<T>(range.Min),
                        std::min<T>(static_cast<T>(range.Max), std::numeric_limits<T>::max()));
    }
  }

  /// @brief Clamps a signed integral value to within `range`.
  template <NumericRange range, SignedIntegral T, typename U>
  KRYS_NODISCARD constexpr T ClampToRange(U value) noexcept
  {
    if constexpr (range.Min == -NumericRange::Inf && range.Max == NumericRange::Inf)
    {
      return ClampTo<T>(value, std::numeric_limits<T>::min(), std::numeric_limits<T>::max());
    }
    else if constexpr (range.Min == -NumericRange::Inf)
    {
      return ClampTo<T>(value, std::numeric_limits<T>::min(),
                        std::min<T>(static_cast<T>(range.Max), std::numeric_limits<T>::max()));
    }
    else if constexpr (range.Max == NumericRange::Inf)
    {
      return ClampTo<T>(value, std::max<T>(static_cast<T>(range.Min), std::numeric_limits<T>::min()),
                        std::numeric_limits<T>::max());
    }
    else
    {
      return ClampTo<T>(value, std::max<T>(static_cast<T>(range.Min), std::numeric_limits<T>::min()),
                        std::min<T>(static_cast<T>(range.Max), std::numeric_limits<T>::max()));
    }
  }
}
