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
#include "Krystal.Web/CSS/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"

namespace krys::web::css::computed
{
  using VerticalAlignLength = computed::LengthPercentage<>;

  /// @see https://www.w3.org/TR/CSS22/visudet.html#propdef-vertical-align

  // FIXME: We implement the version of `vertical-align` from CSS 2. In CSS Inline 3, it has been changed to a
  // shorthand property with grammar `[ first | last] || <'alignment-baseline'> || <'baseline-shift'>`.
  /// @see https://drafts.csswg.org/css-inline/#propdef-vertical-align

  struct VerticalAlign
  {
    using Length = VerticalAlignLength;

    VerticalAlign(keywords::Baseline keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(keywords::Sub keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(keywords::Super keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(keywords::Top keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(keywords::TextTop keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(keywords::Middle keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(keywords::Bottom keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(keywords::TextBottom keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(keywords::InternalBaselineMiddle keyword) noexcept : _value {keyword}
    {
    }

    VerticalAlign(Length &&length) noexcept : _value {krys::move(length)}
    {
    }

    KRYS_NODISCARD bool IsBaseline() const noexcept
    {
      return krys::HoldsAlternative<keywords::Baseline>(_value);
    }

    KRYS_NODISCARD bool IsSub() const noexcept
    {
      return krys::HoldsAlternative<keywords::Sub>(_value);
    }

    KRYS_NODISCARD bool IsSuper() const noexcept
    {
      return krys::HoldsAlternative<keywords::Super>(_value);
    }

    KRYS_NODISCARD bool IsTop() const noexcept
    {
      return krys::HoldsAlternative<keywords::Top>(_value);
    }

    KRYS_NODISCARD bool IsTextTop() const noexcept
    {
      return krys::HoldsAlternative<keywords::TextTop>(_value);
    }

    KRYS_NODISCARD bool IsMiddle() const noexcept
    {
      return krys::HoldsAlternative<keywords::Middle>(_value);
    }

    KRYS_NODISCARD bool IsBottom() const noexcept
    {
      return krys::HoldsAlternative<keywords::Bottom>(_value);
    }

    KRYS_NODISCARD bool IsTextBottom() const noexcept
    {
      return krys::HoldsAlternative<keywords::TextBottom>(_value);
    }

    KRYS_NODISCARD bool IsWebkitBaselineMiddle() const noexcept
    {
      return krys::HoldsAlternative<keywords::InternalBaselineMiddle>(_value);
    }

    KRYS_NODISCARD bool IsLength() const noexcept
    {
      return krys::HoldsAlternative<Length>(_value);
    }

    KRYS_NODISCARD Maybe<Length> TryLength() const noexcept
    {
      return IsLength() ? Maybe(std::get<Length>(_value)) : null;
    }

    template <typename U>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept
    {
      return krys::HoldsAlternative<U>(_value);
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const VerticalAlign &) const noexcept = default;

  private:
    friend struct traits::Blend<VerticalAlign>;

    Variant<keywords::Baseline, keywords::Sub, keywords::Super, keywords::Top, keywords::TextTop,
            keywords::Middle, keywords::Bottom, keywords::TextBottom, keywords::InternalBaselineMiddle,
            VerticalAlignLength>
      _value;
  };

  KRYS_NODISCARD inline VerticalAlign InitialVerticalAlign() noexcept
  {
    return keywords::Baseline {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::VerticalAlign>
  {
    KRYS_NODISCARD computed::VerticalAlign operator()(const specified::VerticalAlign &,
                                                      const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::VerticalAlign>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::VerticalAlign &,
                                        const computed::VerticalAlign &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::VerticalAlign &,
                                                    const computed::VerticalAlign &) noexcept;

    KRYS_NODISCARD computed::VerticalAlign operator()(const computed::VerticalAlign &,
                                                      const computed::VerticalAlign &,
                                                      const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::VerticalAlign> : VariantShape
  {
  };
}
