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
#include "Krystal.Web/Css/ScrollAnimations/Computed/ScrollFunction.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Computed/ViewFunction.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::specified
{
  struct SingleAnimationTimeline;
}

namespace krys::web::css::computed
{
  // <single-animation-timeline> = auto | none | <custom-ident> | <scroll()> | <view()>
  // https://www.w3.org/TR/css-animations-2/#typedef-single-animation-timeline
  struct SingleAnimationTimeline
  {
    SingleAnimationTimeline(keywords::Auto keyword) noexcept : _value {keyword}
    {
    }

    SingleAnimationTimeline(keywords::None keyword) noexcept : _value {keyword}
    {
    }

    SingleAnimationTimeline(CustomIdentifier identifier) noexcept : _value {krys::move(identifier)}
    {
    }

    SingleAnimationTimeline(computed::ScrollFunction &&scrollFunction) noexcept
        : _value {krys::move(scrollFunction)}
    {
    }

    SingleAnimationTimeline(computed::ViewFunction &&viewFunction) noexcept
        : _value {krys::move(viewFunction)}
    {
    }

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return std::holds_alternative<keywords::Auto>(_value);
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return std::holds_alternative<keywords::None>(_value);
    }

    KRYS_NODISCARD bool IsCustomIdentifier() const noexcept
    {
      return std::holds_alternative<CustomIdentifier>(_value);
    }

    KRYS_NODISCARD Maybe<CustomIdentifier> TryCustomIdentifier() const noexcept
    {
      return IsCustomIdentifier() ? std::make_optional(std::get<CustomIdentifier>(_value)) : null;
    }

    KRYS_NODISCARD bool IsScrollFunction() const noexcept
    {
      return std::holds_alternative<computed::ScrollFunction>(_value);
    }

    KRYS_NODISCARD Maybe<computed::ScrollFunction> TryScrollFunction() const noexcept
    {
      return IsScrollFunction() ? std::make_optional(std::get<computed::ScrollFunction>(_value)) : null;
    }

    KRYS_NODISCARD bool IsViewFunction() const noexcept
    {
      return std::holds_alternative<computed::ViewFunction>(_value);
    }

    KRYS_NODISCARD Maybe<computed::ViewFunction> TryViewFunction() const noexcept
    {
      return IsViewFunction() ? std::make_optional(std::get<computed::ViewFunction>(_value)) : null;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const SingleAnimationTimeline &) const noexcept = default;

  private:
    Variant<keywords::Auto, keywords::None, CustomIdentifier, computed::ScrollFunction,
            computed::ViewFunction>
      _value;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::SingleAnimationTimeline>
  {
    KRYS_NODISCARD computed::SingleAnimationTimeline operator()(const specified::SingleAnimationTimeline &,
                                                                const StyleBuilderState &) noexcept;
  };

  template <>
  struct Shape<computed::SingleAnimationTimeline> : VariantShape
  {
  };
}
