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
#include "Krystal.Web/CSS/Transforms/Specified/Perspective.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeyword.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-transforms-2/#propdef-perspective
  struct Perspective : ValueOrKeyword<computed::Length<NonNegative, float>, keywords::None>
  {
    using Base::Base;
    using Length = typename Base::Value;
    using Specified = specified::Perspective;

    /// @brief The distance at @p zoom, at least 1px.
    KRYS_NODISCARD float UsedPerspective(ZoomFactor zoom) const noexcept
    {
      return std::max(1.0f, TryValue().value_or(1.0f).ResolveZoom(zoom));
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return IsKeyword();
    }

    KRYS_NODISCARD bool IsLength() const noexcept
    {
      return IsValue();
    }
  };

  static_assert(sizeof(Perspective) == sizeof(float));

  KRYS_NODISCARD inline Perspective InitialPerspective() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::Perspective>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Perspective &,
                                        const computed::Perspective &) noexcept;

    KRYS_NODISCARD computed::Perspective operator()(const computed::Perspective &,
                                                    const computed::Perspective &,
                                                    const BlendingContext &) noexcept;
  };
}
