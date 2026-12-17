/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/CSS/Borders/BorderRadiusSerialisation.hpp"
#include "Krystal.Web/CSS/Borders/Specified/Types/BorderRadius.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRoundedRect.hpp"
#include "Krystal.Web/Graphics/Geometry/RectCorners.hpp"

namespace krys::web::css::computed
{
  using BorderRadiusValue =
    SpaceSeparated<Coalescing<WidthAndHeight<computed::LengthPercentage<NonNegative>>>>;

  /// @see https://drafts.csswg.org/css-backgrounds-3/#propdef-border-radius
  struct BorderRadius : RectCorners<BorderRadiusValue>
  {
    BorderRadius(BorderRadiusValue value) noexcept
        : RectCorners<BorderRadiusValue> {value, value, value, value}
    {
    }

    BorderRadius(BorderRadiusValue topLeft, BorderRadiusValue topRight, BorderRadiusValue bottomLeft,
                 BorderRadiusValue bottomRight) noexcept
        : RectCorners<BorderRadiusValue> {krys::move(topLeft), krys::move(topRight), krys::move(bottomLeft),
                                          krys::move(bottomRight)}
    {
    }

    BorderRadius(RectCorners<BorderRadiusValue> &&corners) noexcept
        : RectCorners<BorderRadiusValue> {krys::move(corners)}
    {
    }

    KRYS_NODISCARD bool operator==(const BorderRadius &) const noexcept = default;
  };

  KRYS_NODISCARD inline BorderRadiusValue InitialBorderTopLeftRadius() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline BorderRadiusValue InitialBorderTopRightRadius() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline BorderRadiusValue InitialBorderBottomRightRadius() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }

  KRYS_NODISCARD inline BorderRadiusValue InitialBorderBottomLeftRadius() noexcept
  {
    using namespace css::literals;
    return 0_css_px;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::BorderRadius>
  {
    KRYS_NODISCARD computed::BorderRadius operator()(const specified::BorderRadius &,
                                                     const ComputationContext &) noexcept;
  };
}

namespace krys::web::css::traits
{
  /// @brief Its corners, through `RectCorners`' accessors.
  template <>
  struct Shape<computed::BorderRadius>
  {
    constexpr static auto Kind = ShapeKind::Tuple;
    constexpr static size_t Size = 4uz;

    template <size_t I>
    KRYS_NODISCARD constexpr static const auto &Get(const computed::BorderRadius &value) noexcept
    {
      if constexpr (I == 0uz)
      {
        return value.TopLeft();
      }
      else if constexpr (I == 1uz)
      {
        return value.TopRight();
      }
      else if constexpr (I == 2uz)
      {
        return value.BottomLeft();
      }
      else
      {
        return value.BottomRight();
      }
    }
  };

  template <>
  struct ToUsed<computed::BorderRadius, RoundedRect::Radii>
  {
    KRYS_NODISCARD RoundedRect::Radii operator()(const computed::BorderRadius &, SizeF, ZoomFactor) noexcept;
  };

  template <>
  struct ToUsed<computed::BorderRadius, LayoutRoundedRect::Radii>
  {
    KRYS_NODISCARD LayoutRoundedRect::Radii operator()(const computed::BorderRadius &, LayoutSize,
                                                       ZoomFactor) noexcept;
  };
}
