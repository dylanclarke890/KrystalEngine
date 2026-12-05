/*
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/FillRule.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"

namespace krys::web::css::specified
{
  // <coordinate-pair> = <length-percentage>{2}
  using CoordinatePair = SpaceSeparatedPoint<LengthPercentage<>>;

  // <by-to> = by | to
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-by-to
  // Indicates if a command is relative or absolute.
  using CommandAffinity = Variant<keywords::By, keywords::To>;

  // <arc-sweep> = cw | ccw
  using ArcSweep = Variant<keywords::Cw, keywords::Ccw>;

  // <arc-size> = large | small
  using ArcSize = Variant<keywords::Large, keywords::Small>;

  // <control-point-anchor> = start | end | origin
  using ControlPointAnchor = Variant<keywords::Start, keywords::End, keywords::Origin>;

  // <to-position> = to <position>
  struct ToPosition
  {
    constexpr static auto Affinity = keywords::To {};

    Position Offset;

    KRYS_NODISCARD bool operator==(const ToPosition &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ToPosition, Offset);

  // <by-coordinate-pair> = by <coordinate-pair>
  struct ByCoordinatePair
  {
    constexpr static auto Affinity = keywords::By {};

    CoordinatePair Offset;

    KRYS_NODISCARD bool operator==(const ByCoordinatePair &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ByCoordinatePair, Offset);

  // <relative-control-point> = [<coordinate-pair> [from [start | end | origin]]?]
  // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct RelativeControlPoint
  {
    using AnchorType = ControlPointAnchor;

    CoordinatePair Offset;
    Maybe<AnchorType> Anchor;

    KRYS_NODISCARD bool operator==(const RelativeControlPoint &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const RelativeControlPoint &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    else if constexpr (I == 1)
    {
      return value.Anchor;
    }
  }

  // <to-control-point> = [<position> | <relative-control-point>]
  // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct AbsoluteControlPoint
  {
    using AnchorType = ControlPointAnchor;

    Position Offset;
    Maybe<AnchorType> Anchor;

    KRYS_NODISCARD bool operator==(const AbsoluteControlPoint &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const AbsoluteControlPoint &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    else if constexpr (I == 1)
    {
      return value.Anchor;
    }
  }

  // <move-command> = move [to <position>] | [by <coordinate-pair>]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-move-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct MoveCommand
  {
    using To = ToPosition;
    using By = ByCoordinatePair;

    constexpr static auto Name = ValueId::Move;

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const MoveCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(MoveCommand, ToBy);

  // <line-command> = line [to <position>] | [by <coordinate-pair>]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-line-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct LineCommand
  {
    using To = ToPosition;
    using By = ByCoordinatePair;

    constexpr static auto Name = ValueId::Line;

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const LineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(LineCommand, ToBy);

  // <horizontal-line-command> = hline [ to [ <length-percentage> | left | center | right | x-start | x-end ]
  //                                  | by <length-percentage> ]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611
  struct HLineCommand
  {
    constexpr static auto Name = ValueId::Hline;

    struct To
    {
      constexpr static auto Affinity = keywords::To {};

      TwoComponentPositionHorizontal Offset;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static auto Affinity = keywords::By {};

      LengthPercentage<> Offset;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const HLineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(HLineCommand::By, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(HLineCommand::To, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(HLineCommand, ToBy);

  // <vertical-line-command> = vline [ to [ <length-percentage> | top | center | bottom | y-start | y-end ]
  //                                | by <length-percentage> ]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611
  struct VLineCommand
  {
    constexpr static auto Name = ValueId::Vline;

    struct To
    {
      constexpr static auto Affinity = keywords::To {};

      TwoComponentPositionVertical Offset;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static auto Affinity = keywords::By {};

      LengthPercentage<> Offset;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const VLineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(VLineCommand::By, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(VLineCommand::To, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(VLineCommand, ToBy);

  // <curve-command> = curve [to <position> with <to-control-point> [/ <to-control-point>]?]
  //                       | [by <coordinate-pair> with <relative-control-point>
  //                          [/ <relative-control-point>]?]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-curve-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct CurveCommand
  {
    constexpr static auto Name = ValueId::Curve;

    struct To
    {
      constexpr static auto Affinity = keywords::To {};

      Position Offset;
      AbsoluteControlPoint ControlPoint1;
      Maybe<AbsoluteControlPoint> ControlPoint2;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static auto Affinity = keywords::By {};

      CoordinatePair Offset;
      RelativeControlPoint ControlPoint1;
      Maybe<RelativeControlPoint> ControlPoint2;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const CurveCommand &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CurveCommand::To &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    else if constexpr (I == 1)
    {
      return value.ControlPoint1;
    }
    else if constexpr (I == 2)
    {
      return value.ControlPoint2;
    }
  }

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CurveCommand::By &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    else if constexpr (I == 1)
    {
      return value.ControlPoint1;
    }
    else if constexpr (I == 2)
    {
      return value.ControlPoint2;
    }
  }

  KRYS_DEFINE_TYPE_WRAPPER_GET(CurveCommand, ToBy);

  // <smooth-command> = smooth [to <position> [with <to-control-point>]?]
  //                         | [by <coordinate-pair> [with <relative-control-point>]?]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-smooth-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct SmoothCommand
  {
    constexpr static auto Name = ValueId::Smooth;

    struct To
    {
      constexpr static auto Affinity = keywords::To {};

      Position Offset;
      Maybe<AbsoluteControlPoint> ControlPoint;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static auto Affinity = keywords::By {};

      CoordinatePair Offset;
      Maybe<RelativeControlPoint> ControlPoint;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const SmoothCommand &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const SmoothCommand::To &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    else if constexpr (I == 1)
    {
      return value.ControlPoint;
    }
  }

  template <size_t I>
  KRYS_NODISCARD const auto &get(const SmoothCommand::By &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    else if constexpr (I == 1)
    {
      return value.ControlPoint;
    }
  }

  KRYS_DEFINE_TYPE_WRAPPER_GET(SmoothCommand, ToBy);

  // <arc-command> = arc [to <position>] | [by <coordinate-pair>] of <length-percentage>{1,2}
  //                     [<arc-sweep>? || <arc-size>? || [rotate <angle>]?]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-arc-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct ArcCommand
  {
    using To = ToPosition;
    using By = ByCoordinatePair;
    using SizeOfEllipse = MinimallySerialisingSpaceSeparatedSize<LengthPercentage<>>;

    constexpr static auto Name = ValueId::Arc;

    Variant<To, By> ToBy;
    SizeOfEllipse Size;
    web::css::specified::ArcSweep ArcSweep;
    web::css::specified::ArcSize ArcSize;
    Angle<> Rotation;

    KRYS_NODISCARD bool operator==(const ArcCommand &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ArcCommand &value) noexcept
  {
    if constexpr (!I)
    {
      return value.ToBy;
    }
    else if constexpr (I == 1)
    {
      return value.Size;
    }
    else if constexpr (I == 2)
    {
      return value.ArcSweep;
    }
    else if constexpr (I == 3)
    {
      return value.ArcSize;
    }
    else if constexpr (I == 4)
    {
      return value.Rotation;
    }
  }

  // <close> = close
  // https://drafts.csswg.org/css-shapes-2/#valdef-shape-close
  using CloseCommand = keywords::Close;

  // <shape-command> = <move-command> | <line-command> | <hv-line-command> | <curve-command>
  //                 | <smooth-command> | <arc-command> | close
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-command
  using ShapeCommand = Variant<MoveCommand, LineCommand, HLineCommand, VLineCommand, CurveCommand,
                               SmoothCommand, ArcCommand, CloseCommand>;

  // shape() = shape( <'fill-rule'>? from <coordinate-pair>, <shape-command>#)
  // https://drafts.csswg.org/css-shapes-2/#shape-function
  struct Shape
  {
    using CommandsType = CommaSeparatedList<ShapeCommand>;

    Maybe<web::css::specified::FillRule> FillRule;
    // FIXME: The spec says this should be a <coordinate-pair>, but the tests and some comments indicate it
    // has changed to position.
    Position StartingPoint;
    CommandsType Commands;

    KRYS_NODISCARD bool operator==(const Shape &) const noexcept = default;
  };

  using ShapeFunction = FunctionNotation<ValueId::Shape, Shape>;

  template <size_t I>
  KRYS_NODISCARD const auto &get(const Shape &value) noexcept
  {
    if constexpr (!I)
    {
      return value.FillRule;
    }
    else if constexpr (I == 1)
    {
      return value.StartingPoint;
    }
    else if constexpr (I == 2)
    {
      return value.Commands;
    }
  }
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::ToPosition>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::ToPosition &) noexcept;
  };

  template <>
  struct Serialiser<specified::ByCoordinatePair>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::ByCoordinatePair &) noexcept;
  };

  template <>
  struct Serialiser<specified::RelativeControlPoint>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::RelativeControlPoint &) noexcept;
  };

  template <>
  struct Serialiser<specified::AbsoluteControlPoint>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::AbsoluteControlPoint &) noexcept;
  };

  template <>
  struct Serialiser<specified::MoveCommand>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::MoveCommand &) noexcept;
  };

  template <>
  struct Serialiser<specified::LineCommand>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::LineCommand &) noexcept;
  };

  template <>
  struct Serialiser<specified::HLineCommand::To>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::HLineCommand::To &) noexcept;
  };

  template <>
  struct Serialiser<specified::HLineCommand::By>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::HLineCommand::By &) noexcept;
  };

  template <>
  struct Serialiser<specified::HLineCommand>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::HLineCommand &) noexcept;
  };

  template <>
  struct Serialiser<specified::VLineCommand::To>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::VLineCommand::To &) noexcept;
  };

  template <>
  struct Serialiser<specified::VLineCommand::By>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::VLineCommand::By &) noexcept;
  };

  template <>
  struct Serialiser<specified::VLineCommand>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::VLineCommand &) noexcept;
  };

  template <>
  struct Serialiser<specified::CurveCommand::To>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::CurveCommand::To &) noexcept;
  };

  template <>
  struct Serialiser<specified::CurveCommand::By>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::CurveCommand::By &) noexcept;
  };

  template <>
  struct Serialiser<specified::CurveCommand>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::CurveCommand &) noexcept;
  };

  template <>
  struct Serialiser<specified::SmoothCommand::To>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::SmoothCommand::To &) noexcept;
  };

  template <>
  struct Serialiser<specified::SmoothCommand::By>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::SmoothCommand::By &) noexcept;
  };

  template <>
  struct Serialiser<specified::SmoothCommand>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::SmoothCommand &) noexcept;
  };

  template <>
  struct Serialiser<specified::ArcCommand>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::ArcCommand &) noexcept;
  };

  template <>
  struct Serialiser<specified::Shape>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::Shape &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ToPosition, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ByCoordinatePair, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::RelativeControlPoint, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::AbsoluteControlPoint, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::MoveCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::LineCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::HLineCommand::To, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::HLineCommand::By, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::HLineCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::VLineCommand::To, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::VLineCommand::By, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::VLineCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CurveCommand::To, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CurveCommand::By, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CurveCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SmoothCommand::To, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SmoothCommand::By, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SmoothCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ArcCommand, 5)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::Shape, 3)
