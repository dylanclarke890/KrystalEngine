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
  struct OffsetAnchor;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-anchor
  struct OffsetAnchor
  {
    OffsetAnchor(keywords::Auto keyword) noexcept : _value {keyword}
    {
    }

    OffsetAnchor(computed::Position &&position) noexcept : _value {krys::move(position)}
    {
    }

    OffsetAnchor(const computed::Position &position) noexcept : _value {position}
    {
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<keywords::Auto>();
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

    KRYS_NODISCARD bool operator==(const OffsetAnchor &) const noexcept = default;

  private:
    Variant<keywords::Auto, computed::Position> _value;
  };

  template <typename T>
  bool OffsetAnchor::HoldsAlternative() const noexcept
  {
    return std::holds_alternative<T>(_value);
  }

  template <typename... F>
  decltype(auto) OffsetAnchor::SwitchOn(F &&...f) const noexcept
  {
    return krys::SwitchOn(_value, std::forward<F>(f)...);
  }

  KRYS_NODISCARD inline OffsetAnchor InitialOffsetAnchor() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::OffsetAnchor>
  {
    KRYS_NODISCARD computed::OffsetAnchor operator()(const specified::OffsetAnchor &,
                                                     const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::OffsetAnchor>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::OffsetAnchor &,
                                        const computed::OffsetAnchor &) noexcept;

    KRYS_NODISCARD bool
      RequiresInterpolationForAccumulativeIteration(const computed::OffsetAnchor &,
                                                    const computed::OffsetAnchor &) noexcept;

    KRYS_NODISCARD computed::OffsetAnchor operator()(const computed::OffsetAnchor &,
                                                     const computed::OffsetAnchor &,
                                                     const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::OffsetAnchor> : VariantShape
  {
  };
}
