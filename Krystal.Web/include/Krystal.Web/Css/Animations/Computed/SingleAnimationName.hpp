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

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Scoping/Computed/ScopedName.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::specified
{
  struct SingleAnimationName;
}

namespace krys::web::css::computed
{
  // <single-animation-name> = none | <keyframes-name>
  // https://www.w3.org/TR/css-animations-1/#propdef-animation-name
  struct SingleAnimationName
  {
    SingleAnimationName(css::keywords::None) noexcept : _value {css::computed::ScopedName {null}}
    {
    }

    SingleAnimationName(css::computed::ScopedName &&keyframesName) noexcept
        : _value {krys::move(keyframesName)}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return _value.Name == null;
    }

    KRYS_NODISCARD bool IsKeyframesName() const noexcept
    {
      return _value.Name != null;
    }

    KRYS_NODISCARD Maybe<css::computed::ScopedName> TryKeyframesName() const noexcept
    {
      return IsKeyframesName() ? Maybe<css::computed::ScopedName> {_value} : std::nullopt;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(css::keywords::None {});
      }
      return visitor(_value);
    }

    KRYS_NODISCARD bool operator==(const SingleAnimationName &) const noexcept = default;

  private:
    css::computed::ScopedName _value;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::SingleAnimationName>
  {
    KRYS_NODISCARD computed::SingleAnimationName operator()(const specified::SingleAnimationName &,
                                                            const css::StyleBuilderState &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SingleAnimationName)
