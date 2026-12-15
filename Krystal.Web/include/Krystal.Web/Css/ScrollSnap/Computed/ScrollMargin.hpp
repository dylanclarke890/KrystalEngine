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

#include "Krystal.Web/Css/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css
{
  class StyleBuilderState;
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
    using Fixed = computed::Length<>;

    ScrollMarginEdge(const Fixed &fixed) noexcept : _value(fixed)
    {
    }

    ScrollMarginEdge(UnitConstant<LengthUnit::Px> constant) noexcept : _value(constant)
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
    friend struct traits::ToUsed<ScrollMarginEdge, LayoutUnit>;
    friend struct traits::ToUsed<ScrollMarginEdge, float>;

    computed::Length<> _value;
  };

  // <'scroll-margin'> = <length>{1,4}
  // https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-margin
  using ScrollMarginBox = SpaceSeparated<Coalescing<RectEdges<ScrollMarginEdge>>>;
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ScrollMarginEdge>
  {
    KRYS_NODISCARD computed::ScrollMarginEdge operator()(const specified::Length<> &,
                                                         const StyleBuilderState &) noexcept;
  };
}

namespace krys::web::css
{
  namespace traits
  {
    template <>
    struct ToUsed<computed::ScrollMarginEdge, LayoutUnit>
    {
      KRYS_NODISCARD LayoutUnit operator()(const computed::ScrollMarginEdge &, LayoutUnit referenceLength,
                                           ZoomFactor) noexcept;

      KRYS_NODISCARD LayoutUnit operator()(const computed::ScrollMarginEdge &, ZoomFactor) noexcept;
    };

    template <>
    struct ToUsed<computed::ScrollMarginEdge, float>
    {
      KRYS_NODISCARD float operator()(const computed::ScrollMarginEdge &, float referenceLength,
                                      ZoomFactor) noexcept;

      KRYS_NODISCARD float operator()(const computed::ScrollMarginEdge &, ZoomFactor) noexcept;
    };
  }

  // MARK: - Extent

  KRYS_NODISCARD LayoutBoxExtent ExtentForRect(const computed::ScrollMarginBox &, const LayoutRect &,
                                               ZoomFactor) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::ScrollMarginEdge> : VariantShape
  {
  };
}
