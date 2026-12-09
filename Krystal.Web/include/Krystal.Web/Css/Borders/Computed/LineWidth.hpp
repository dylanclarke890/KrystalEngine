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
    using Length = css::computed::Length<css::NonNegative>;

    Length Value;

    constexpr LineWidth(Length length) noexcept : Value {length}
    {
    }

    constexpr LineWidth(css::UnitConstant<css::LengthUnit::Px> constant) noexcept : Value {constant}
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

  using LineWidthBox = css::SpaceSeparated<css::Coalescing<RectEdges<css::computed::LineWidth>>>;
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::LineWidth>
  {
    KRYS_NODISCARD computed::LineWidth operator()(const specified::LineWidth &,
                                                  const css::StyleBuilderState &) noexcept;
  };
}

namespace krys::web::css
{
  template <typename Result>
  struct Evaluation<css::computed::LineWidth, Result>
  {
    KRYS_NODISCARD constexpr Result operator()(const css::computed::LineWidth &value,
                                               ZoomNeeded zoom) noexcept
    {
      return Result(value.Value.ResolveZoom(zoom));
    }
  };

  template <>
  struct Evaluation<css::computed::LineWidthBox, FloatBoxExtent>
  {
    KRYS_NODISCARD FloatBoxExtent operator()(const css::computed::LineWidthBox &, ZoomNeeded) noexcept;
  };

  template <>
  struct Evaluation<css::computed::LineWidthBox, LayoutBoxExtent>
  {
    KRYS_NODISCARD LayoutBoxExtent operator()(const css::computed::LineWidthBox &, ZoomNeeded) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::LineWidth)
