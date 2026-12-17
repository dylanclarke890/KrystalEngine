/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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
#include "Krystal.Web/CSS/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-box/#margin-physical
  struct MarginEdge : computed::LengthPercentageOrKeywordBase<All, true, keywords::Auto>
  {
    using Base::Base;

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<keywords::Auto>();
    }
  };

  /// @see https://drafts.csswg.org/css-box/#propdef-margin
  using MarginBox = SpaceSeparated<Coalescing<RectEdges<MarginEdge>>>;

  KRYS_NODISCARD inline MarginEdge InitialMarginTop() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline MarginEdge InitialMarginRight() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline MarginEdge InitialMarginBottom() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline MarginEdge InitialMarginLeft() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::MarginEdge>
  {
    KRYS_NODISCARD computed::MarginEdge operator()(const specified::MarginEdge &,
                                                   const ComputationContext &) noexcept;
  };

  template <>
  struct Shape<computed::MarginEdge> : VariantShape
  {
  };
}
