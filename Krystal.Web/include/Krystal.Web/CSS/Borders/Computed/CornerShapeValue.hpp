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
#include "Krystal.Web/CSS/Borders/Specified/CornerShapeValue.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  // NOTE: the keyword value "infinity" is represented as the standard double value
  // `std::numeric_limits<double>::infinity()`.
  using SuperellipseFunction = FunctionNotation<KeywordId::Superellipse, computed::Number<NonNegative>>;

  /// @see https://drafts.csswg.org/css-borders-4/#typedef-corner-shape-value
  struct CornerShapeValue
  {
    SuperellipseFunction Superellipse;

    constexpr CornerShapeValue(keywords::Round) noexcept : Superellipse {2.0}
    {
    }

    constexpr CornerShapeValue(keywords::Scoop) noexcept : Superellipse {0.5}
    {
    }

    constexpr CornerShapeValue(keywords::Bevel) noexcept : Superellipse {1.0}
    {
    }

    constexpr CornerShapeValue(keywords::Notch) noexcept : Superellipse {0.0}
    {
    }

    constexpr CornerShapeValue(keywords::Straight) noexcept
        : Superellipse {std::numeric_limits<double>::infinity()}
    {
    }

    constexpr CornerShapeValue(keywords::Squircle) noexcept : Superellipse {4.0}
    {
    }

    constexpr CornerShapeValue(SuperellipseFunction value) noexcept : Superellipse {value}
    {
    }

    template <typename F>
    decltype(auto) SwitchOn(F functor) const noexcept
    {
      if (*this == CornerShapeValue(keywords::Round {}))
      {
        return functor(keywords::Round {});
      }
      if (*this == CornerShapeValue(keywords::Scoop {}))
      {
        return functor(keywords::Scoop {});
      }
      if (*this == CornerShapeValue(keywords::Bevel {}))
      {
        return functor(keywords::Bevel {});
      }
      if (*this == CornerShapeValue(keywords::Notch {}))
      {
        return functor(keywords::Notch {});
      }
      if (*this == CornerShapeValue(keywords::Straight {}))
      {
        return functor(keywords::Straight {});
      }
      if (*this == CornerShapeValue(keywords::Squircle {}))
      {
        return functor(keywords::Squircle {});
      }
      return functor(Superellipse);
    }

    KRYS_NODISCARD bool operator==(const CornerShapeValue &) const noexcept = default;
  };

  KRYS_NODISCARD constexpr CornerShapeValue InitialCornerTopLeftShape() noexcept
  {
    return keywords::Round {};
  }

  KRYS_NODISCARD constexpr CornerShapeValue InitialCornerTopRightShape() noexcept
  {
    return keywords::Round {};
  }

  KRYS_NODISCARD constexpr CornerShapeValue InitialCornerBottomRightShape() noexcept
  {
    return keywords::Round {};
  }

  KRYS_NODISCARD constexpr CornerShapeValue InitialCornerBottomLeftShape() noexcept
  {
    return keywords::Round {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::CornerShapeValue>
  {
    KRYS_NODISCARD computed::CornerShapeValue operator()(const specified::CornerShapeValue &,
                                                         const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::CornerShapeValue>
  {
    KRYS_NODISCARD computed::CornerShapeValue operator()(const computed::CornerShapeValue &,
                                                         const computed::CornerShapeValue &,
                                                         const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::CornerShapeValue> : VariantShape
  {
  };
}
