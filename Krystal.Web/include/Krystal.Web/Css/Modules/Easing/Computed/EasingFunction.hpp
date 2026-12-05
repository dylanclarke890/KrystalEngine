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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/TimingFunction.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  /// @brief A keyword naming a cubic Bézier easing.
  enum class CubicBezierKeyword : uint8
  {
    Ease,
    EaseIn,
    EaseOut,
    EaseInOut,
  };

  // <easing-function> = linear | <cubic-bezier-easing-function> | <step-easing-function>
  // https://www.w3.org/TR/css-easing-1/#typedef-easing-function
  struct EasingFunction
  {
    TimingFunction Value;
    /// @brief The keyword the easing was given as, if it's one of the cubic Bézier keywords: it serialises
    /// as the keyword rather than as its curve.
    Maybe<CubicBezierKeyword> Keyword;

    /// @brief The easing @p keyword names.
    KRYS_NODISCARD static EasingFunction FromKeyword(CubicBezierKeyword keyword) noexcept;

    KRYS_NODISCARD bool operator==(const EasingFunction &) const noexcept = default;
  };
}

namespace krys::web
{
  namespace css::specified
  {
    struct EasingFunction;
  }

  namespace style
  {
    // MARK: - Deprecated Conversions

    KRYS_NODISCARD TimingFunction
      CreateTimingFunctionDeprecated(const css::specified::EasingFunction &) noexcept;

    /// @brief The timing function @p value gives; empty if it isn't an easing function.
    KRYS_NODISCARD Maybe<TimingFunction> CreateTimingFunctionDeprecated(const css::Value &) noexcept;

    /// @brief @p function as an `<easing-function>`, for the Web Animations API: a cubic Bézier curve with a
    /// keyword's control points as the keyword, and `steps()` jumping at the end without its position.
    KRYS_NODISCARD utf8_string CssText(const TimingFunction &function) noexcept;

    // MARK: - Conversion

    template <>
    struct CSSValueConversion<css::computed::EasingFunction>
    {
      KRYS_NODISCARD css::computed::EasingFunction operator()(BuilderState &, const css::Value &) noexcept;
    };

    template <>
    struct CSSValueCreation<css::computed::EasingFunction>
    {
      KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                                const css::computed::EasingFunction &) noexcept;
    };

    // MARK: - Serialization

    template <>
    struct Serialiser<css::computed::EasingFunction>
    {
      void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                      const css::computed::EasingFunction &) noexcept;
    };
  }
}
