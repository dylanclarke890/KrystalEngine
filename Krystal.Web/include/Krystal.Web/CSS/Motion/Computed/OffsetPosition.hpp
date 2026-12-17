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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Computed/Position.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css::specified
{
  struct OffsetPosition;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-position
  struct OffsetPosition
  {
    OffsetPosition(keywords::Auto keyword) noexcept : _value {keyword}
    {
    }

    OffsetPosition(keywords::Normal keyword) noexcept : _value {keyword}
    {
    }

    OffsetPosition(computed::Position &&position) noexcept : _value {krys::move(position)}
    {
    }

    OffsetPosition(const computed::Position &position) noexcept : _value {position}
    {
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<keywords::Auto>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsNormal() const noexcept
    {
      return HoldsAlternative<keywords::Normal>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsPosition() const noexcept
    {
      return HoldsAlternative<computed::Position>();
    }

    KRYS_NODISCARD Maybe<computed::Position> TryPosition() const noexcept
    {
      return IsPosition() ? Maybe(std::get<computed::Position>(_value)) : null;
    }

    template <typename>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept;

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...) const noexcept;

    KRYS_NODISCARD bool operator==(const OffsetPosition &) const noexcept = default;

  private:
    Variant<keywords::Auto, keywords::Normal, computed::Position> _value;
  };

  template <typename T>
  bool OffsetPosition::HoldsAlternative() const noexcept
  {
    return std::holds_alternative<T>(_value);
  }

  template <typename... F>
  decltype(auto) OffsetPosition::SwitchOn(F &&...f) const noexcept
  {
    return krys::SwitchOn(_value, std::forward<F>(f)...);
  }

  KRYS_NODISCARD inline OffsetPosition InitialOffsetPosition() noexcept
  {
    return keywords::Normal {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::OffsetPosition>
  {
    KRYS_NODISCARD computed::OffsetPosition operator()(const specified::OffsetPosition &,
                                                       const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::OffsetPosition>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::OffsetPosition &,
                                        const computed::OffsetPosition &) noexcept;

    KRYS_NODISCARD bool
      RequiresInterpolationForAccumulativeIteration(const computed::OffsetPosition &,
                                                    const computed::OffsetPosition &) noexcept;

    KRYS_NODISCARD computed::OffsetPosition operator()(const computed::OffsetPosition &,
                                                       const computed::OffsetPosition &,
                                                       const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::OffsetPosition> : VariantShape
  {
  };
}
