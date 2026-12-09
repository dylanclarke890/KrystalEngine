/*
 * Copyright (C) 2008-2021 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/AlphaPremultiplication.hpp"
#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // MARK: - Common Types

  using Horizontal = Variant<keywords::Left, keywords::Right>;
  using Vertical = Variant<keywords::Top, keywords::Bottom>;

  using RadialGradientExtent =
    Variant<keywords::ClosestCorner, keywords::ClosestSide, keywords::FarthestCorner, keywords::FarthestSide>;

  // MARK: - Gradient Color Interpolation Definitions.

  struct GradientColorInterpolationMethod
  {
    enum class Default : bool
    {
      SRGB,
      OKLab,
    };

    ColourInterpolationMethod Method;
    Default DefaultMethod;

    KRYS_NODISCARD static GradientColorInterpolationMethod
      LegacyMethod(krys::AlphaPremultiplication alphaPremultiplication) noexcept
    {
      return {{ColourInterpolationMethod::SRGB {}, alphaPremultiplication}, Default::SRGB};
    }

    KRYS_NODISCARD bool operator==(const GradientColorInterpolationMethod &) const noexcept = default;
  };

  // MARK: - Gradient Color Stop Definitions.

  template <typename Stop>
  using GradientColorStopList = CommaSeparated<SmallList<Stop, 2>>;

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

  using GradientAngularColorStopColor = Markable<css::specified::Color>;
  using GradientAngularColorStopPosition = Maybe<AnglePercentage<>>;
  using GradientAngularColorStop =
    GradientColorStop<GradientAngularColorStopColor, GradientAngularColorStopPosition>;
  using GradientAngularColorStopList = GradientColorStopList<GradientAngularColorStop>;

  using GradientLinearColorStopColor = Markable<css::specified::Color>;
  using GradientLinearColorStopPosition = Maybe<LengthPercentage<>>;
  using GradientLinearColorStop =
    GradientColorStop<GradientLinearColorStopColor, GradientLinearColorStopPosition>;
  using GradientLinearColorStopList = GradientColorStopList<GradientLinearColorStop>;

  // MARK: - LinearGradient

  struct LinearGradient
  {
    using GradientLineType =
      Variant<Angle<>, Horizontal, Vertical, SpaceSeparated<std::tuple<Horizontal, Vertical>>>;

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
    using Extent = RadialGradientExtent;

    struct Ellipse
    {
      using SizeType = SpaceSeparated<Array<LengthPercentage<NonNegative>, 2>>;

      Variant<SizeType, Extent> Size;
      Maybe<web::css::specified::Position> Position;

      KRYS_NODISCARD bool operator==(const Ellipse &) const noexcept = default;
    };

    struct Circle
    {
      using Length = css::specified::Length<NonNegative>;

      Variant<Length, Extent> Size;
      Maybe<web::css::specified::Position> Position;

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
      Maybe<web::css::specified::Angle<>> Angle;
      Maybe<web::css::specified::Position> Position;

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
    FunctionNotation<ValueId::LinearGradient, LinearGradient>,
    FunctionNotation<ValueId::RepeatingLinearGradient, LinearGradient>,

    // Radial
    FunctionNotation<ValueId::RadialGradient, RadialGradient>,
    FunctionNotation<ValueId::RepeatingRadialGradient, RadialGradient>,

    // Conic
    FunctionNotation<ValueId::ConicGradient, ConicGradient>,
    FunctionNotation<ValueId::RepeatingConicGradient, ConicGradient>>;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::LinearGradient>
  {
    KRYS_NODISCARD Maybe<specified::LinearGradient> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::RadialGradient>
  {
    KRYS_NODISCARD Maybe<specified::RadialGradient> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::ConicGradient>
  {
    KRYS_NODISCARD Maybe<specified::ConicGradient> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };

  template <>
  struct CollectDependencies<specified::GradientColorInterpolationMethod>
  {
    constexpr void operator()(ComputedStyleDependencies &,
                              const specified::GradientColorInterpolationMethod &) noexcept
    {
    }
  };

  template <>
  struct Serialise<specified::GradientAngularColorStop>
  {
    void operator()(StringBuilder &builder, const specified::GradientAngularColorStop &stop) noexcept;
  };

  template <>
  struct Serialise<specified::GradientLinearColorStop>
  {
    void operator()(StringBuilder &builder, const specified::GradientLinearColorStop &stop) noexcept;
  };

  template <>
  struct Serialise<specified::LinearGradient>
  {
    void operator()(StringBuilder &builder, const specified::LinearGradient &gradient) noexcept;
  };

  template <>
  struct Serialise<specified::RadialGradient::Ellipse>
  {
    void operator()(StringBuilder &builder, const specified::RadialGradient::Ellipse &ellipse) noexcept;
  };

  template <>
  struct Serialise<specified::RadialGradient::Circle>
  {
    void operator()(StringBuilder &builder, const specified::RadialGradient::Circle &circle) noexcept;
  };

  template <>
  struct Serialise<specified::RadialGradient>
  {
    void operator()(StringBuilder &builder, const specified::RadialGradient &gradient) noexcept;
  };

  template <>
  struct Serialise<specified::ConicGradient::GradientBoxType>
  {
    void operator()(StringBuilder &builder,
                    const specified::ConicGradient::GradientBoxType &gradientBox) noexcept;
  };

  template <>
  struct Serialise<specified::ConicGradient>
  {
    void operator()(StringBuilder &builder, const specified::ConicGradient &gradient) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::LinearGradient, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::RadialGradient::Ellipse, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::RadialGradient::Circle, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::RadialGradient, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ConicGradient::GradientBoxType, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ConicGradient, 3)

template <typename C, typename P>
constexpr inline bool krys::web::css::TreatAsTupleLike<krys::web::css::specified::GradientColorStop<C, P>> =
  true;

namespace std
{
  template <typename C, typename P>
  class tuple_size<krys::web::css::specified::GradientColorStop<C, P>>
      : public std::integral_constant<size_t, 2>
  {
  };

  template <size_t I, typename C, typename P>
  class tuple_element<I, krys::web::css::specified::GradientColorStop<C, P>>
  {
  public:
    using type = decltype(krys::web::css::specified::get<I>(
      std::declval<krys::web::css::specified::GradientColorStop<C, P>>()));
  };
}
