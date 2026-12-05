/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Gradient.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Position.hpp"

namespace krys::web
{
  class Gradient;
}

namespace krys::web::css::computed
{
  // MARK: - Common Types

  using Horizontal = css::specified::Horizontal;
  using Vertical = css::specified::Vertical;

  using RadialGradientExtent = css::specified::RadialGradientExtent;

  // MARK: - Gradient Color Interpolation Definitions.

  using GradientColorInterpolationMethod = css::specified::GradientColorInterpolationMethod;

  // MARK: - Gradient Color Stop Definitions.

  template <typename Stop>
  using GradientColorStopList = css::CommaSeparatedList<Stop, 2>;

  template <typename C, typename P>
  struct GradientColorStop
  {
    using ColorType = C;
    using PositionType = P;
    using List = GradientColorStopList<GradientColorStop<C, P>>;

    ColorType Color;
    PositionType Position;

    KRYS_NODISCARD bool operator==(const GradientColorStop<C, P> &) const noexcept = default;
  };

  template <typename C, typename P>
  GradientColorStop(C color, P position) -> GradientColorStop<C, P>;

  template <size_t I, typename C, typename P>
  KRYS_NODISCARD const auto &get(const GradientColorStop<C, P> &stop) noexcept
  {
    if constexpr (!I)
    {
      return stop.Color;
    }
    else if constexpr (I == 1)
    {
      return stop.Position;
    }
  }

  using GradientAngularColorStopColor = Markable<css::computed::Color>;
  using GradientAngularColorStopPosition = Maybe<css::computed::AnglePercentage<>>;
  using GradientAngularColorStop =
    GradientColorStop<GradientAngularColorStopColor, GradientAngularColorStopPosition>;
  using GradientAngularColorStopList = GradientColorStopList<GradientAngularColorStop>;

  using GradientLinearColorStopColor = Markable<css::computed::Color>;
  using GradientLinearColorStopPosition = Maybe<css::computed::LengthPercentage<>>;
  using GradientLinearColorStop =
    GradientColorStop<GradientLinearColorStopColor, GradientLinearColorStopPosition>;
  using GradientLinearColorStopList = GradientColorStopList<GradientLinearColorStop>;

  // MARK: - LinearGradient

  struct LinearGradient
  {
    using GradientLineType =
      Variant<css::computed::Angle<>, Horizontal, Vertical, css::SpaceSeparatedTuple<Horizontal, Vertical>>;

    GradientColorInterpolationMethod ColourInterpolationMethod;
    GradientLineType GradientLine;
    GradientLinearColorStopList Stops;

    KRYS_NODISCARD bool operator==(const LinearGradient &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const LinearGradient &gradient) noexcept
  {
    if constexpr (!I)
    {
      return gradient.ColourInterpolationMethod;
    }
    else if constexpr (I == 1)
    {
      return gradient.GradientLine;
    }
    else if constexpr (I == 2)
    {
      return gradient.Stops;
    }
  }

  // MARK: - RadialGradient

  struct RadialGradient
  {
    using Extent = css::specified::RadialGradient::Extent;

    struct Ellipse
    {
      using SizeType = css::SpaceSeparatedArray<css::computed::LengthPercentage<css::NonNegative>, 2>;
      Variant<SizeType, Extent> Size;
      Maybe<css::computed::Position> Position;

      KRYS_NODISCARD bool operator==(const Ellipse &) const noexcept = default;
    };

    struct Circle
    {
      using Length = css::computed::Length<css::NonNegative>;
      Variant<Length, Extent> Size;
      Maybe<css::computed::Position> Position;

      KRYS_NODISCARD bool operator==(const Circle &) const noexcept = default;
    };

    using GradientBoxType = Variant<Ellipse, Circle>;

    GradientColorInterpolationMethod ColourInterpolationMethod;
    GradientBoxType GradientBox;
    GradientLinearColorStopList Stops;

    KRYS_NODISCARD bool operator==(const RadialGradient &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const RadialGradient::Ellipse &ellipse) noexcept
  {
    if constexpr (!I)
    {
      return ellipse.Size;
    }
    else if constexpr (I == 1)
    {
      return ellipse.Position;
    }
  }

  template <size_t I>
  KRYS_NODISCARD const auto &get(const RadialGradient::Circle &circle) noexcept
  {
    if constexpr (!I)
    {
      return circle.Size;
    }
    else if constexpr (I == 1)
    {
      return circle.Position;
    }
  }

  template <size_t I>
  KRYS_NODISCARD const auto &get(const RadialGradient &gradient) noexcept
  {
    if constexpr (!I)
    {
      return gradient.ColourInterpolationMethod;
    }
    else if constexpr (I == 1)
    {
      return gradient.GradientBox;
    }
    else if constexpr (I == 2)
    {
      return gradient.Stops;
    }
  }

  // MARK: - ConicGradient

  struct ConicGradient
  {
    struct GradientBoxType
    {
      Maybe<css::computed::Angle<>> Angle;
      Maybe<css::computed::Position> Position;

      KRYS_NODISCARD bool operator==(const GradientBoxType &) const noexcept = default;
    };

    GradientColorInterpolationMethod ColourInterpolationMethod;
    GradientBoxType GradientBox;
    GradientAngularColorStopList Stops;

    KRYS_NODISCARD bool operator==(const ConicGradient &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ConicGradient::GradientBoxType &gradientBox) noexcept
  {
    if constexpr (!I)
    {
      return gradientBox.Angle;
    }
    else if constexpr (I == 1)
    {
      return gradientBox.Position;
    }
  }

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ConicGradient &gradient) noexcept
  {
    if constexpr (!I)
    {
      return gradient.ColourInterpolationMethod;
    }
    else if constexpr (I == 1)
    {
      return gradient.GradientBox;
    }
    else if constexpr (I == 2)
    {
      return gradient.Stops;
    }
  }

  // MARK: - Gradient (variant)

  using Gradient = Variant<
    // Linear
    css::FunctionNotation<css::ValueId::LinearGradient, LinearGradient>,
    css::FunctionNotation<css::ValueId::RepeatingLinearGradient, LinearGradient>,

    // Radial
    css::FunctionNotation<css::ValueId::RadialGradient, RadialGradient>,
    css::FunctionNotation<css::ValueId::RepeatingRadialGradient, RadialGradient>,

    // Conic
    css::FunctionNotation<css::ValueId::ConicGradient, ConicGradient>,
    css::FunctionNotation<css::ValueId::RepeatingConicGradient, ConicGradient>>;
}

namespace krys::web::style
{
  template <>
  constexpr inline bool TreatAsNonConverting<css::computed::GradientColorInterpolationMethod> = true;

  // Creates a platform gradient from the style representation.
  KRYS_NODISCARD Ref<web::Gradient> CreatePlatformGradient(const css::computed::Gradient &, const SizeF &,
                                                           const RenderStyle &) noexcept;

  // Returns whether it caching based on the gradient's stops is allowed.
  KRYS_NODISCARD bool StopsAreCacheable(const css::computed::Gradient &) noexcept;

  // Returns whether the gradient is opaque.
  KRYS_NODISCARD bool IsOpaque(const css::computed::Gradient &, const RenderStyle &) noexcept;

  KRYS_DEFINE_TYPE_MAPPING(css::specified::LinearGradient, css::computed::LinearGradient)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::RadialGradient::Ellipse, css::computed::RadialGradient::Ellipse)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::RadialGradient::Circle, css::computed::RadialGradient::Circle)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::RadialGradient, css::computed::RadialGradient)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::ConicGradient::GradientBoxType,
                           css::computed::ConicGradient::GradientBoxType)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::ConicGradient, css::computed::ConicGradient)

  template <>
  struct ToCSS<css::computed::GradientAngularColorStop>
  {
    KRYS_NODISCARD css::specified::GradientAngularColorStop
      operator()(const css::computed::GradientAngularColorStop &, const RenderStyle &) noexcept;
  };

  template <>
  struct ToCSS<css::computed::GradientLinearColorStop>
  {
    KRYS_NODISCARD css::specified::GradientLinearColorStop
      operator()(const css::computed::GradientLinearColorStop &, const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::GradientAngularColorStop>
  {
    KRYS_NODISCARD css::computed::GradientAngularColorStop
      operator()(const css::specified::GradientAngularColorStop &, const BuilderState &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::GradientLinearColorStop>
  {
    KRYS_NODISCARD css::computed::GradientLinearColorStop
      operator()(const css::specified::GradientLinearColorStop &, const BuilderState &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::LinearGradient, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::RadialGradient::Ellipse, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::RadialGradient::Circle, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::RadialGradient, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ConicGradient::GradientBoxType, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ConicGradient, 3)

template <typename C, typename P>
constexpr inline bool krys::web::css::TreatAsTupleLike<krys::web::css::computed::GradientColorStop<C, P>> =
  true;

namespace std
{
  template <typename C, typename P>
  class tuple_size<krys::web::css::computed::GradientColorStop<C, P>>
      : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename C, typename P>
  class tuple_element<I, krys::web::css::computed::GradientColorStop<C, P>>
  {
  public:
    using type = decltype(krys::web::css::computed::get<I>(
      std::declval<krys::web::css::computed::GradientColorStop<C, P>>()));
  };
}
