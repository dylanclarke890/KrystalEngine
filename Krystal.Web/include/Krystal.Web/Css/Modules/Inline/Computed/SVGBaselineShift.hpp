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

#include "Krystal.Web/Css/Modules/Inline/Specified/BaselineShift.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"

namespace krys::web::css::computed
{
  struct SVGBaselineShiftLength : css::computed::LengthWrapperBase<css::computed::LengthPercentage<>>
  {
    using Base::Base;
  };

  // <'baseline-shift'> = baseline | sub | super | <length-percentage>
  // https://drafts.csswg.org/css-inline-3/#propdef-baseline-shift
  // FIXME: css-inline-3's grammar, <length-percentage> | sub | super | top | center | bottom, with 0 as
  // initial.
  struct SVGBaselineShift
  {
    using Length = SVGBaselineShiftLength;

    SVGBaselineShift(css::keywords::Baseline keyword) noexcept : _value {keyword}
    {
    }

    SVGBaselineShift(css::keywords::Sub keyword) noexcept : _value {keyword}
    {
    }

    SVGBaselineShift(css::keywords::Super keyword) noexcept : _value {keyword}
    {
    }

    SVGBaselineShift(Length &&length) noexcept : _value {krys::move(length)}
    {
    }

    KRYS_NODISCARD bool IsBaseline() const noexcept
    {
      return krys::HoldsAlternative<css::keywords::Baseline>(_value);
    }

    KRYS_NODISCARD bool IsSub() const noexcept
    {
      return krys::HoldsAlternative<css::keywords::Sub>(_value);
    }

    KRYS_NODISCARD bool IsSuper() const noexcept
    {
      return krys::HoldsAlternative<css::keywords::Super>(_value);
    }

    KRYS_NODISCARD bool IsLength() const noexcept
    {
      return krys::HoldsAlternative<Length>(_value);
    }

    KRYS_NODISCARD Maybe<Length> TryLength() const noexcept
    {
      return IsLength() ? Maybe(std::get<Length>(_value)) : std::nullopt;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const SVGBaselineShift &) const noexcept = default;

  private:
    friend struct style::Blending<SVGBaselineShift>;

    Variant<css::keywords::Baseline, css::keywords::Sub, css::keywords::Super, SVGBaselineShiftLength> _value;
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct SpecifiedConversion<css::computed::SVGBaselineShift>
  {
    KRYS_NODISCARD css::computed::SVGBaselineShift operator()(BuilderState &,
                                                              const css::specified::BaselineShift &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::SVGBaselineShift>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::SVGBaselineShift &,
                                        const css::computed::SVGBaselineShift &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::SVGBaselineShift &,
                                                    const css::computed::SVGBaselineShift &) noexcept;

    KRYS_NODISCARD css::computed::SVGBaselineShift Blend(const css::computed::SVGBaselineShift &,
                                                         const css::computed::SVGBaselineShift &,
                                                         const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SVGBaselineShiftLength)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SVGBaselineShift)
