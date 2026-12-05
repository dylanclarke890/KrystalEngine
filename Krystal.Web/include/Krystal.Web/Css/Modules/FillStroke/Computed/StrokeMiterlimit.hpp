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

#include "Krystal.Web/Css/Modules/Values/Computed/PrimitiveNumeric.hpp"

namespace krys::web::css::computed
{
  // <'stroke-miterlimit'> = <number [0,∞]>
  // FIXME: The current spec grammar is `<number [1,∞]>`, though this does not match what SVG specified.
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-miterlimit
  struct StrokeMiterlimit
  {
    using Number = css::computed::Number<css::NonNegative, float>;

    Number Value;

    constexpr StrokeMiterlimit(Number number) noexcept : Value {number}
    {
    }

    constexpr StrokeMiterlimit(Number::ResolvedValueType literal) noexcept : Value {literal}
    {
    }

    constexpr StrokeMiterlimit(css::ValueLiteral<css::NumberUnit::Number> literal) noexcept : Value {literal}
    {
    }

    KRYS_NODISCARD constexpr bool operator==(const StrokeMiterlimit &) const noexcept = default;

    KRYS_NODISCARD constexpr auto operator<=>(const StrokeMiterlimit &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(StrokeMiterlimit, Value)
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::StrokeMiterlimit)
