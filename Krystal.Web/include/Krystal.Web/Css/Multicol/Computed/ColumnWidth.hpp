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
#include "Krystal.Web/Css/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::computed
{
  // <'column-width'> = auto | <length [0,∞]>
  // https://www.w3.org/TR/css-multicol-1/#propdef-column-width
  struct ColumnWidth
      : css::ValueOrKeyword<css::computed::Length<css::NonNegative, float>, css::keywords::Auto>
  {
    using Base::Base;
    using Length = typename Base::Value;
    using Specified = css::specified::LengthOrAuto;

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return IsKeyword();
    }

    KRYS_NODISCARD bool IsLength() const noexcept
    {
      return IsValue();
    }

    KRYS_NODISCARD Maybe<Length> TryLength() const noexcept
    {
      return TryValue();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::ColumnWidth>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ColumnWidth &,
                                        const computed::ColumnWidth &) noexcept;

    KRYS_NODISCARD computed::ColumnWidth operator()(const computed::ColumnWidth &,
                                                    const computed::ColumnWidth &,
                                                    const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ColumnWidth)
