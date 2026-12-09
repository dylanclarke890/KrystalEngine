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

#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/Evaluation.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::style
{
  class BuilderState;
}

namespace krys::web
{
  class LayoutUnit;
}

namespace krys::web::css::computed
{
  // <'scroll-margin-*'> = <length>
  // https://drafts.csswg.org/css-scroll-snap-1/#margin-longhands-physical
  struct ScrollMarginEdge
  {
    using Fixed = css::computed::Length<>;

    ScrollMarginEdge(const Fixed &fixed) noexcept : _value(fixed)
    {
    }

    ScrollMarginEdge(css::UnitConstant<css::LengthUnit::Px> constant) noexcept : _value(constant)
    {
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsZero() const noexcept
    {
      return _value.IsZero();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsPositive() const noexcept
    {
      return _value.IsPositive();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsNegative() const noexcept
    {
      return _value.IsNegative();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      return visitor(_value);
    }

    KRYS_NODISCARD bool operator==(const ScrollMarginEdge &) const noexcept = default;

  private:
    friend struct style::Evaluation<ScrollMarginEdge, LayoutUnit>;
    friend struct style::Evaluation<ScrollMarginEdge, float>;

    css::computed::Length<> _value;
  };

  // <'scroll-margin'> = <length>{1,4}
  // https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-margin
  using ScrollMarginBox = css::SpaceSeparated<css::Coalescing<RectEdges<ScrollMarginEdge>>>;
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ScrollMarginEdge>
  {
    KRYS_NODISCARD computed::ScrollMarginEdge operator()(const specified::Length<> &,
                                                         const style::BuilderState &) noexcept;
  };
}

namespace krys::web::style
{
  template <>
  struct Evaluation<css::computed::ScrollMarginEdge, LayoutUnit>
  {
    KRYS_NODISCARD LayoutUnit operator()(const css::computed::ScrollMarginEdge &, LayoutUnit referenceLength,
                                         style::ZoomNeeded) noexcept;

    KRYS_NODISCARD LayoutUnit operator()(const css::computed::ScrollMarginEdge &, style::ZoomNeeded) noexcept;
  };

  template <>
  struct Evaluation<css::computed::ScrollMarginEdge, float>
  {
    KRYS_NODISCARD float operator()(const css::computed::ScrollMarginEdge &, float referenceLength,
                                    style::ZoomNeeded) noexcept;

    KRYS_NODISCARD float operator()(const css::computed::ScrollMarginEdge &, style::ZoomNeeded) noexcept;
  };

  // MARK: - Extent

  KRYS_NODISCARD LayoutBoxExtent ExtentForRect(const css::computed::ScrollMarginBox &,
                                               const LayoutRect &) noexcept;
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ScrollMarginEdge)
