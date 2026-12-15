/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Easing/Specified/Types/CubicBezierEasingFunction.hpp"
#include "Krystal.Web/Css/Easing/Specified/Types/LinearEasingFunction.hpp"
#include "Krystal.Web/Css/Easing/Specified/Types/StepsEasingFunction.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief `step-start` and `step-end` are held as the steps() they're equivalent to, which is how they
  /// serialise.
  /// @grammar <easing-function> = <linear-easing-function> | <cubic-bezier-easing-function> | <step-easing-function>
  /// @grammar <linear-easing-function> = linear | <linear()>
  /// @grammar <cubic-bezier-easing-function> = ease | ease-in | ease-out | ease-in-out | <cubic-bezier()>
  /// @grammar <step-easing-function> = step-start | step-end | <steps()>
  /// @see https://drafts.csswg.org/css-easing-2/#typedef-easing-function
  struct EasingFunction : OneOf<
                            // <linear()>
                            keywords::Linear, // Equivalent to linear(0, 1)
                            LinearEasingFunction,
                            // <cubic-bezier()>
                            keywords::Ease,      // Equivalent to cubic-bezier(0.25, 0.1, 0.25, 1)
                            keywords::EaseIn,    // Equivalent to cubic-bezier(0.42, 0, 1, 1)
                            keywords::EaseOut,   // Equivalent to cubic-bezier(0, 0, 0.58, 1)
                            keywords::EaseInOut, // Equivalent to cubic-bezier(0.42, 0, 0.58, 1)
                            CubicBezierEasingFunction,
                            // <steps()>
                            StepsEasingFunction>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::EasingFunction>
  {
    KRYS_NODISCARD Maybe<specified::EasingFunction> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };
}
