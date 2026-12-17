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
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeyword.hpp"

namespace krys::web::css::specified
{
  struct SVGMarkerResource;
}

namespace krys::web::css::computed
{
  // NOTE: `context-fill` and `context-stroke` are not implemented.
  /// @see https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  struct SVGMarkerResource : ValueOrKeyword<computed::Url, keywords::None>
  {
    using Base::Base;

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return IsKeyword();
    }

    KRYS_NODISCARD bool IsUrl() const noexcept
    {
      return IsValue();
    }

    KRYS_NODISCARD Maybe<computed::Url> TryUrl() const noexcept
    {
      return TryValue();
    }
  };

  KRYS_NODISCARD inline SVGMarkerResource InitialMarkerStart() noexcept
  {
    return keywords::None {};
  }

  KRYS_NODISCARD inline SVGMarkerResource InitialMarkerMid() noexcept
  {
    return keywords::None {};
  }

  KRYS_NODISCARD inline SVGMarkerResource InitialMarkerEnd() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::SVGMarkerResource>
  {
    KRYS_NODISCARD computed::SVGMarkerResource operator()(const specified::SVGMarkerResource &,
                                                          const ComputationContext &) noexcept;
  };
}
