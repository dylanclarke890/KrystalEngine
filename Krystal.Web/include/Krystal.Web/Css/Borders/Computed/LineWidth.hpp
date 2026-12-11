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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include <cmath>

namespace krys::web
{
  using FloatBoxExtent = RectEdges<float>;
  using LayoutBoxExtent = RectEdges<LayoutUnit>;
}

namespace krys::web::css::computed
{
  // <line-width> = <length [0,∞]> | thin | medium | thick
  // https://drafts.csswg.org/css-backgrounds/#typedef-line-width
  struct LineWidth
  {
    using Length = computed::Length<NonNegative>;

    Length Value;

    constexpr LineWidth(Length length) noexcept : Value {length}
    {
    }

    constexpr LineWidth(UnitConstant<LengthUnit::Px> constant) noexcept : Value {constant}
    {
    }

    KRYS_NODISCARD constexpr bool IsZero() const noexcept
    {
      return Value.IsZero();
    }

    KRYS_NODISCARD constexpr bool IsPositive() const noexcept
    {
      return Value.IsPositive();
    }

    KRYS_NODISCARD explicit constexpr operator bool() const noexcept
    {
      return !IsZero();
    }

    KRYS_NODISCARD constexpr bool operator==(const LineWidth &) const noexcept = default;

    KRYS_NODISCARD constexpr auto operator<=>(const LineWidth &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(LineWidth, Value);

  using LineWidthBox = SpaceSeparated<Coalescing<RectEdges<computed::LineWidth>>>;
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::LineWidth>
  {
    KRYS_NODISCARD computed::LineWidth operator()(const specified::LineWidth &,
                                                  const StyleBuilderState &) noexcept;
  };

  /// @brief Serialises the width snapped as it's used, without the zoom, as `getComputedStyle()` reports it.
  template <>
  struct Serialise<computed::LineWidth>
  {
    void operator()(StringBuilder &, const computed::LineWidth &, const RenderStyle &) noexcept;
  };
}

namespace krys::web::css
{
  /// @brief @p length (in CSS pixels) snapped as a border width: a whole number of device pixels, at least
  /// one unless it's 0.
  KRYS_NODISCARD float SnapAsBorderWidth(float length, float deviceScaleFactor) noexcept;

  /// @brief The used width of @p value: zoomed, then snapped as a border width. The computed width isn't
  /// snapped, since how many device pixels it is depends on the zoom.
  /// @note The specification snaps the computed value, before the zoom applies, which leaves a zoomed width
  /// that isn't a whole number of device pixels; Chrome snaps the zoomed width too.
  /// @see https://drafts.csswg.org/css-backgrounds-4/#snap-as-a-border-width
  KRYS_NODISCARD float UsedLineWidth(const computed::LineWidth &value, ZoomFactor zoom) noexcept;

  template <typename Result>
  struct Evaluation<computed::LineWidth, Result>
  {
    KRYS_NODISCARD Result operator()(const computed::LineWidth &value, ZoomFactor zoom) noexcept
    {
      return Result(UsedLineWidth(value, zoom));
    }
  };

  template <>
  struct Evaluation<computed::LineWidthBox, FloatBoxExtent>
  {
    KRYS_NODISCARD FloatBoxExtent operator()(const computed::LineWidthBox &, ZoomFactor) noexcept;
  };

  template <>
  struct Evaluation<computed::LineWidthBox, LayoutBoxExtent>
  {
    KRYS_NODISCARD LayoutBoxExtent operator()(const computed::LineWidthBox &, ZoomFactor) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::LineWidth)

namespace krys::web::css::computed
{
  /// @brief The width `medium` names, which is each border width's initial value.
  constexpr LineWidth MediumLineWidth {3.0f};

  KRYS_NODISCARD constexpr LineWidth InitialBorderTopWidth() noexcept
  {
    return MediumLineWidth;
  }

  KRYS_NODISCARD constexpr LineWidth InitialBorderRightWidth() noexcept
  {
    return MediumLineWidth;
  }

  KRYS_NODISCARD constexpr LineWidth InitialBorderBottomWidth() noexcept
  {
    return MediumLineWidth;
  }

  KRYS_NODISCARD constexpr LineWidth InitialBorderLeftWidth() noexcept
  {
    return MediumLineWidth;
  }
}
