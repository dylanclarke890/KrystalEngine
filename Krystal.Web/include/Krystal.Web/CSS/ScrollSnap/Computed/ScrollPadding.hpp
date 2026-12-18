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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#padding-longhands-physical
  struct ScrollPaddingEdge : computed::LengthPercentageOrKeyword<NonNegative, keywords::Auto>
  {
    using Base::Base;
  };

  /// @see https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-padding
  using ScrollPaddingBox = SpaceSeparated<Coalescing<RectEdges<ScrollPaddingEdge>>>;

  KRYS_NODISCARD inline ScrollPaddingEdge InitialScrollPaddingTop() noexcept
  {
    return keywords::Auto {};
  }

  KRYS_NODISCARD inline ScrollPaddingEdge InitialScrollPaddingRight() noexcept
  {
    return keywords::Auto {};
  }

  KRYS_NODISCARD inline ScrollPaddingEdge InitialScrollPaddingBottom() noexcept
  {
    return keywords::Auto {};
  }

  KRYS_NODISCARD inline ScrollPaddingEdge InitialScrollPaddingLeft() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css
{
  namespace traits
  {
    template <>
    struct ToUsed<computed::ScrollPaddingEdge, LayoutUnit>
    {
      KRYS_NODISCARD LayoutUnit operator()(const computed::ScrollPaddingEdge &, LayoutUnit referenceLength,
                                           ZoomFactor) noexcept;
    };

    template <>
    struct ToUsed<computed::ScrollPaddingEdge, float>
    {
      KRYS_NODISCARD float operator()(const computed::ScrollPaddingEdge &, float referenceLength,
                                      ZoomFactor) noexcept;
    };
  }

  // MARK: - Extent

  KRYS_NODISCARD LayoutBoxExtent ExtentForRect(const computed::ScrollPaddingBox &, const LayoutRect &,
                                               ZoomFactor) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::ScrollPaddingEdge> : VariantShape
  {
  };
}
