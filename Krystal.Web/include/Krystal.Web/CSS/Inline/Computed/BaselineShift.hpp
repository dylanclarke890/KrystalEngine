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
#include "Krystal.Web/CSS/Inline/Specified/BaselineShift.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"

namespace krys::web::css::computed
{
  using BaselineShiftLength = computed::LengthPercentage<>;

  /// @see https://drafts.csswg.org/css-inline-3/#propdef-baseline-shift
  // FIXME: Support `top`, `center` and `bottom`.
  struct BaselineShift
  {
    using Length = BaselineShiftLength;

    BaselineShift(keywords::Sub keyword) noexcept : _value {keyword}
    {
    }

    BaselineShift(keywords::Super keyword) noexcept : _value {keyword}
    {
    }

    BaselineShift(Length &&length) noexcept : _value {krys::move(length)}
    {
    }

    BaselineShift(UnitConstant<LengthUnit::Px> constant) noexcept : _value {Length {constant}}
    {
    }

    KRYS_NODISCARD bool IsSub() const noexcept
    {
      return krys::HoldsAlternative<keywords::Sub>(_value);
    }

    KRYS_NODISCARD bool IsSuper() const noexcept
    {
      return krys::HoldsAlternative<keywords::Super>(_value);
    }

    KRYS_NODISCARD bool IsLength() const noexcept
    {
      return krys::HoldsAlternative<Length>(_value);
    }

    KRYS_NODISCARD Maybe<Length> TryLength() const noexcept
    {
      return IsLength() ? Maybe(std::get<Length>(_value)) : null;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const BaselineShift &) const noexcept = default;

  private:
    friend struct traits::Blend<BaselineShift>;

    Variant<keywords::Sub, keywords::Super, BaselineShiftLength> _value;
  };

  KRYS_NODISCARD inline BaselineShift InitialBaselineShift() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::BaselineShift>
  {
    KRYS_NODISCARD computed::BaselineShift operator()(const specified::BaselineShift &,
                                                      const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::BaselineShift>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BaselineShift &,
                                        const computed::BaselineShift &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::BaselineShift &,
                                                    const computed::BaselineShift &) noexcept;

    KRYS_NODISCARD computed::BaselineShift operator()(const computed::BaselineShift &,
                                                      const computed::BaselineShift &,
                                                      const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::BaselineShift> : VariantShape
  {
  };
}
