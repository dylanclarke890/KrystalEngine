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

#include "Krystal.Web/Css/Shapes/Computed/FillRule.hpp"
#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/ShapeFunction.hpp"
#include "Krystal.Web/Css/Shapes/WindRuleComputation.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"

namespace krys::web::css::computed
{
  struct Path;

  // <coordinate-pair> = <length-percentage>{2}
  using CoordinatePair = css::SpaceSeparatedPoint<css::computed::LengthPercentage<>>;

  using CommandAffinity = css::specified::CommandAffinity;
  using ArcSweep = css::specified::ArcSweep;
  using ArcSize = css::specified::ArcSize;

  // <control-point-anchor> = start | end | origin
  using ControlPointAnchor = css::specified::ControlPointAnchor;

  // <to-position> = to <position>
  struct ToPosition
  {
    constexpr static css::computed::CommandAffinity Affinity = css::keywords::To {};

    css::computed::Position Offset;

    KRYS_NODISCARD bool operator==(const css::computed::ToPosition &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::ToPosition, Offset);

  // <by-coordinate-pair> = by <coordinate-pair>
  struct ByCoordinatePair
  {
    constexpr static css::computed::CommandAffinity Affinity = css::keywords::By {};

    css::computed::CoordinatePair Offset;

    KRYS_NODISCARD bool operator==(const css::computed::ByCoordinatePair &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::ByCoordinatePair, Offset);

  // <relative-control-point> = [<coordinate-pair> [from [start | end | origin]]?]
  // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct RelativeControlPoint
  {
    using AnchorType = ControlPointAnchor;
    constexpr static auto DefaultAnchor = AnchorType {css::keywords::Start {}};

    css::computed::CoordinatePair Offset;
    Maybe<AnchorType> Anchor;

    KRYS_NODISCARD bool operator==(const css::computed::RelativeControlPoint &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const css::computed::RelativeControlPoint &value)
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    if constexpr (I == 1)
    {
      return value.Anchor;
    }
  }

  // <to-control-point> = [<position> | <relative-control-point>]
  // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct AbsoluteControlPoint
  {
    using AnchorType = ControlPointAnchor;
    constexpr static auto DefaultAnchor = AnchorType {css::keywords::Origin {}};

    css::computed::Position Offset;
    Maybe<AnchorType> Anchor;

    KRYS_NODISCARD bool operator==(const css::computed::AbsoluteControlPoint &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const css::computed::AbsoluteControlPoint &value)
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    if constexpr (I == 1)
    {
      return value.Anchor;
    }
  }

  // MARK: - Move Command

  // <move-command> = move [to <position>] | [by <coordinate-pair>]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-move-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct MoveCommand
  {
    constexpr static auto Name = css::ValueId::Move;
    using To = ToPosition;
    using By = ByCoordinatePair;
    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const css::computed::MoveCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::MoveCommand, ToBy);

  // MARK: - Line Command

  // <line-command> = line [to <position>] | [by <coordinate-pair>]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-line-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct LineCommand
  {
    constexpr static auto Name = css::ValueId::Line;
    using To = ToPosition;
    using By = ByCoordinatePair;
    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const css::computed::LineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::LineCommand, ToBy);

  // MARK: - HLine Command

  // <horizontal-line-command> = hline [ to [ <length-percentage> | left | center | right | x-start | x-end ]
  // | by <length-percentage> ] https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command Modified
  // by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611
  struct HLineCommand
  {
    constexpr static auto Name = css::ValueId::Hline;

    struct To
    {
      constexpr static css::computed::CommandAffinity Affinity = css::keywords::To {};

      css::computed::TwoComponentPositionHorizontal Offset;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static css::computed::CommandAffinity Affinity = css::keywords::By {};

      css::computed::LengthPercentage<> Offset;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const css::computed::HLineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::HLineCommand::By, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::HLineCommand::To, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::HLineCommand, ToBy);

  // MARK: - VLine Command

  // <vertical-line-command> = vline [ to [ <length-percentage> | top | center | bottom | y-start | y-end ] |
  // by <length-percentage> ] https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command Modified by
  // https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611
  struct VLineCommand
  {
    constexpr static auto Name = css::ValueId::Vline;

    struct To
    {
      constexpr static css::computed::CommandAffinity Affinity = css::keywords::To {};

      css::computed::TwoComponentPositionVertical Offset;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static css::computed::CommandAffinity Affinity = css::keywords::By {};

      css::computed::LengthPercentage<> Offset;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const css::computed::VLineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::VLineCommand::By, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::VLineCommand::To, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::VLineCommand, ToBy);

  // MARK: - Curve Command

  // <curve-command> = curve [to <position> with <to-control-point> [/ <to-control-point>]?]
  //                       | [by <coordinate-pair> with <relative-control-point> [/
  //                       <relative-control-point>]?]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-curve-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct CurveCommand
  {
    constexpr static auto Name = css::ValueId::Curve;

    struct To
    {
      constexpr static css::computed::CommandAffinity Affinity = css::keywords::To {};

      css::computed::Position Offset;
      css::computed::AbsoluteControlPoint ControlPoint1;
      Maybe<css::computed::AbsoluteControlPoint> ControlPoint2;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static css::computed::CommandAffinity Affinity = css::keywords::By {};

      css::computed::CoordinatePair Offset;
      css::computed::RelativeControlPoint ControlPoint1;
      Maybe<css::computed::RelativeControlPoint> ControlPoint2;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const css::computed::CurveCommand &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const css::computed::CurveCommand::To &value)
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    if constexpr (I == 1)
    {
      return value.ControlPoint1;
    }
    if constexpr (I == 2)
    {
      return value.ControlPoint2;
    }
  }

  template <size_t I>
  const auto &get(const css::computed::CurveCommand::By &value)
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    if constexpr (I == 1)
    {
      return value.ControlPoint1;
    }
    if constexpr (I == 2)
    {
      return value.ControlPoint2;
    }
  }

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::CurveCommand, ToBy);

  // MARK: - Smooth Command

  // <smooth-command> = smooth [to <position> [with <to-control-point>]?]
  //                         | [by <coordinate-pair> [with <relative-control-point>]?]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-smooth-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct SmoothCommand
  {
    constexpr static auto Name = css::ValueId::Smooth;

    struct To
    {
      constexpr static css::computed::CommandAffinity Affinity = css::keywords::To {};

      css::computed::Position Offset;
      Maybe<css::computed::AbsoluteControlPoint> ControlPoint;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static css::computed::CommandAffinity Affinity = css::keywords::By {};

      css::computed::CoordinatePair Offset;
      Maybe<css::computed::RelativeControlPoint> ControlPoint;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const css::computed::SmoothCommand &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const css::computed::SmoothCommand::To &value)
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    if constexpr (I == 1)
    {
      return value.ControlPoint;
    }
  }

  template <size_t I>
  const auto &get(const css::computed::SmoothCommand::By &value)
  {
    if constexpr (!I)
    {
      return value.Offset;
    }
    if constexpr (I == 1)
    {
      return value.ControlPoint;
    }
  }

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::SmoothCommand, ToBy);

  // MARK: - Arc Command

  // <arc-command> = arc [to <position>] | [by <coordinate-pair>] of <length-percentage>{1,2} [<arc-sweep>? ||
  // <arc-size>? || [rotate <angle>]?] https://drafts.csswg.org/css-shapes-2/#typedef-shape-arc-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct ArcCommand
  {
    constexpr static auto Name = css::ValueId::Arc;
    using To = ToPosition;
    using By = ByCoordinatePair;
    Variant<To, By> ToBy;

    using SizeOfEllipse = css::MinimallySerialisingSpaceSeparatedSize<css::computed::LengthPercentage<>>;
    SizeOfEllipse Size;

    css::computed::ArcSweep ArcSweep;
    css::computed::ArcSize ArcSize;
    css::computed::Angle<> Rotation;

    KRYS_NODISCARD bool operator==(const css::computed::ArcCommand &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const css::computed::ArcCommand &value)
  {
    if constexpr (!I)
    {
      return value.ToBy;
    }
    if constexpr (I == 1)
    {
      return value.Size;
    }
    if constexpr (I == 2)
    {
      return value.ArcSweep;
    }
    if constexpr (I == 3)
    {
      return value.ArcSize;
    }
    if constexpr (I == 4)
    {
      return value.Rotation;
    }
  }

  // MARK: - Close Command

  // <close> = close
  // https://drafts.csswg.org/css-shapes-2/#valdef-shape-close
  using CloseCommand = css::keywords::Close;

  // MARK: - Shape Command (variant)

  // <shape-command> = <move-command> | <line-command> | <hv-line-command> | <curve-command> |
  // <smooth-command> | <arc-command> | close https://drafts.csswg.org/css-shapes-2/#typedef-shape-command
  using ShapeCommand =
    Variant<css::computed::MoveCommand, css::computed::LineCommand, css::computed::HLineCommand,
            css::computed::VLineCommand, css::computed::CurveCommand, SmoothCommand,
            css::computed::ArcCommand, css::computed::CloseCommand>;

  // MARK: - <shape()>

  // shape() = shape( <'fill-rule'>? from <coordinate-pair>, <shape-command>#)
  // https://drafts.csswg.org/css-shapes-2/#shape-function
  struct Shape
  {
    using CommandsType = css::CommaSeparatedList<css::computed::ShapeCommand>;

    Maybe<css::computed::FillRule> FillRule;
    // FIXME: The spec says this should be a <coordinate-pair>, but the tests and some comments indicate it
    // has changed to position.
    css::computed::Position StartingPoint;
    CommandsType Commands;

    KRYS_NODISCARD bool operator==(const css::computed::Shape &) const noexcept = default;
  };

  using ShapeFunction = css::FunctionNotation<css::ValueId::Shape, css::computed::Shape>;

  template <size_t I>
  const auto &get(const css::computed::Shape &value)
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

  // Returns whether the shape and path can be interpolated together
  // according to the rules in https://drafts.csswg.org/css-shapes-2/#interpolating-shape.

  // Makes a `Shape` representation of `Path`. Returns `null` if the path cannot be parsed.
}

namespace krys::web::style
{
  KRYS_DEFINE_TYPE_MAPPING(css::specified::ToPosition, css::computed::ToPosition)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::ByCoordinatePair, css::computed::ByCoordinatePair)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::RelativeControlPoint, css::computed::RelativeControlPoint)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::AbsoluteControlPoint, css::computed::AbsoluteControlPoint)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::MoveCommand, css::computed::MoveCommand)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::LineCommand, css::computed::LineCommand)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::HLineCommand::To, css::computed::HLineCommand::To)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::HLineCommand::By, css::computed::HLineCommand::By)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::HLineCommand, css::computed::HLineCommand)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::VLineCommand::To, css::computed::VLineCommand::To)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::VLineCommand::By, css::computed::VLineCommand::By)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::VLineCommand, css::computed::VLineCommand)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::CurveCommand, css::computed::CurveCommand)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::CurveCommand::To, css::computed::CurveCommand::To)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::CurveCommand::By, css::computed::CurveCommand::By)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::SmoothCommand, css::computed::SmoothCommand)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::SmoothCommand::To, css::computed::SmoothCommand::To)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::SmoothCommand::By, css::computed::SmoothCommand::By)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::ArcCommand, css::computed::ArcCommand)
  KRYS_DEFINE_TYPE_MAPPING(css::specified::Shape, css::computed::Shape)

  template <>
  struct PathComputation<css::computed::Shape>
  {
    KRYS_NODISCARD web::Path operator()(const css::computed::Shape &, const RectF &) noexcept;
  };

  template <>
  struct WindRuleComputation<css::computed::Shape>
  {
    KRYS_NODISCARD WindRule operator()(const css::computed::Shape &) noexcept;
  };

  KRYS_NODISCARD bool CanBlendShapeWithPath(const css::computed::Shape &,
                                            const css::computed::Path &) noexcept;
  KRYS_NODISCARD Maybe<css::computed::Shape> MakeShapeFromPath(const css::computed::Path &) noexcept;

  template <>
  struct Blending<css::computed::RelativeControlPoint>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::RelativeControlPoint &,
                                        const css::computed::RelativeControlPoint &) noexcept;

    KRYS_NODISCARD static css::computed::RelativeControlPoint
      Blend(const css::computed::RelativeControlPoint &, const css::computed::RelativeControlPoint &,
            const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<css::computed::AbsoluteControlPoint>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::AbsoluteControlPoint &,
                                        const css::computed::AbsoluteControlPoint &) noexcept;

    KRYS_NODISCARD static css::computed::AbsoluteControlPoint
      Blend(const css::computed::AbsoluteControlPoint &, const css::computed::AbsoluteControlPoint &,
            const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<css::computed::ArcCommand>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::ArcCommand &,
                                        const css::computed::ArcCommand &) noexcept;

    KRYS_NODISCARD static css::computed::ArcCommand Blend(const css::computed::ArcCommand &,
                                                          const css::computed::ArcCommand &,
                                                          const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<css::computed::Shape>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::Shape &, const css::computed::Shape &) noexcept;

    KRYS_NODISCARD static css::computed::Shape
      Blend(const css::computed::Shape &, const css::computed::Shape &, const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ToPosition, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ByCoordinatePair, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::RelativeControlPoint, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::AbsoluteControlPoint, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::MoveCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::LineCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::HLineCommand::To, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::HLineCommand::By, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::HLineCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::VLineCommand::To, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::VLineCommand::By, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::VLineCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::CurveCommand::To, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::CurveCommand::By, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::CurveCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::SmoothCommand::To, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::SmoothCommand::By, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::SmoothCommand, 1)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ArcCommand, 5)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Shape, 3)
