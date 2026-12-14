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

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/FillRule.hpp"
#include "Krystal.Web/Css/Shapes/Generic/ShapeFunction.hpp"
#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/ShapeFunction.hpp"
#include "Krystal.Web/Css/Shapes/WindRuleComputation.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::computed
{
  struct Path;

  // <coordinate-pair> = <length-percentage>{2}
  using CoordinatePair = SpaceSeparated<XAndY<computed::LengthPercentage<>>>;

  using CommandAffinity = css::CommandAffinity;
  using ArcSweep = css::ArcSweep;
  using ArcSize = css::ArcSize;
  using ControlPointAnchor = css::ControlPointAnchor;

  // <to-position> = to <position>
  struct ToPosition
  {
    constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::To;

    computed::Position Offset;

    KRYS_NODISCARD bool operator==(const computed::ToPosition &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::ToPosition, Offset);

  // <by-coordinate-pair> = by <coordinate-pair>
  struct ByCoordinatePair
  {
    constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::By;

    computed::CoordinatePair Offset;

    KRYS_NODISCARD bool operator==(const computed::ByCoordinatePair &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::ByCoordinatePair, Offset);

  // <relative-control-point> = [<coordinate-pair> [from [start | end | origin]]?]
  // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct RelativeControlPoint
  {
    using AnchorType = ControlPointAnchor;
    constexpr static auto DefaultAnchor = AnchorType::Start;

    computed::CoordinatePair Offset;
    Maybe<AnchorType> Anchor;

    KRYS_NODISCARD bool operator==(const computed::RelativeControlPoint &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const computed::RelativeControlPoint &value)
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
    constexpr static auto DefaultAnchor = AnchorType::Origin;

    computed::Position Offset;
    Maybe<AnchorType> Anchor;

    KRYS_NODISCARD bool operator==(const computed::AbsoluteControlPoint &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const computed::AbsoluteControlPoint &value)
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
    constexpr static auto Name = KeywordId::Move;
    using To = ToPosition;
    using By = ByCoordinatePair;
    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const computed::MoveCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::MoveCommand, ToBy);

  // MARK: - Line Command

  // <line-command> = line [to <position>] | [by <coordinate-pair>]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-line-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct LineCommand
  {
    constexpr static auto Name = KeywordId::Line;
    using To = ToPosition;
    using By = ByCoordinatePair;
    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const computed::LineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::LineCommand, ToBy);

  // MARK: - HLine Command

  // <horizontal-line-command> = hline [ to [ <length-percentage> | left | center | right | x-start | x-end ]
  // | by <length-percentage> ] https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command Modified
  // by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611
  struct HLineCommand
  {
    constexpr static auto Name = KeywordId::Hline;

    struct To
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::To;

      computed::TwoComponentPositionHorizontal Offset;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::By;

      computed::LengthPercentage<> Offset;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const computed::HLineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::HLineCommand::By, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::HLineCommand::To, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::HLineCommand, ToBy);

  // MARK: - VLine Command

  // <vertical-line-command> = vline [ to [ <length-percentage> | top | center | bottom | y-start | y-end ] |
  // by <length-percentage> ] https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command Modified by
  // https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611
  struct VLineCommand
  {
    constexpr static auto Name = KeywordId::Vline;

    struct To
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::To;

      computed::TwoComponentPositionVertical Offset;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::By;

      computed::LengthPercentage<> Offset;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const computed::VLineCommand &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::VLineCommand::By, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::VLineCommand::To, Offset);
  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::VLineCommand, ToBy);

  // MARK: - Curve Command

  // <curve-command> = curve [to <position> with <to-control-point> [/ <to-control-point>]?]
  //                       | [by <coordinate-pair> with <relative-control-point> [/
  //                       <relative-control-point>]?]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-curve-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct CurveCommand
  {
    constexpr static auto Name = KeywordId::Curve;

    struct To
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::To;

      computed::Position Offset;
      computed::AbsoluteControlPoint ControlPoint1;
      Maybe<computed::AbsoluteControlPoint> ControlPoint2;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::By;

      computed::CoordinatePair Offset;
      computed::RelativeControlPoint ControlPoint1;
      Maybe<computed::RelativeControlPoint> ControlPoint2;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const computed::CurveCommand &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const computed::CurveCommand::To &value)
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
  const auto &get(const computed::CurveCommand::By &value)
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

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::CurveCommand, ToBy);

  // MARK: - Smooth Command

  // <smooth-command> = smooth [to <position> [with <to-control-point>]?]
  //                         | [by <coordinate-pair> [with <relative-control-point>]?]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-smooth-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct SmoothCommand
  {
    constexpr static auto Name = KeywordId::Smooth;

    struct To
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::To;

      computed::Position Offset;
      Maybe<computed::AbsoluteControlPoint> ControlPoint;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static computed::CommandAffinity Affinity = computed::CommandAffinity::By;

      computed::CoordinatePair Offset;
      Maybe<computed::RelativeControlPoint> ControlPoint;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const computed::SmoothCommand &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const computed::SmoothCommand::To &value)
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
  const auto &get(const computed::SmoothCommand::By &value)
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

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::SmoothCommand, ToBy);

  // MARK: - Arc Command

  // <arc-command> = arc [to <position>] | [by <coordinate-pair>] of <length-percentage>{1,2} [<arc-sweep>? ||
  // <arc-size>? || [rotate <angle>]?] https://drafts.csswg.org/css-shapes-2/#typedef-shape-arc-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773
  struct ArcCommand
  {
    constexpr static auto Name = KeywordId::Arc;
    using To = ToPosition;
    using By = ByCoordinatePair;
    Variant<To, By> ToBy;

    using SizeOfEllipse = SpaceSeparated<Coalescing<WidthAndHeight<computed::LengthPercentage<>>>>;
    SizeOfEllipse Size;

    computed::ArcSweep ArcSweep;
    computed::ArcSize ArcSize;
    computed::Angle<> Rotation;

    KRYS_NODISCARD bool operator==(const computed::ArcCommand &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const computed::ArcCommand &value)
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
  using CloseCommand = keywords::Close;

  // MARK: - Shape Command (variant)

  // <shape-command> = <move-command> | <line-command> | <hv-line-command> | <curve-command> |
  // <smooth-command> | <arc-command> | close https://drafts.csswg.org/css-shapes-2/#typedef-shape-command
  using ShapeCommand =
    Variant<computed::MoveCommand, computed::LineCommand, computed::HLineCommand, computed::VLineCommand,
            computed::CurveCommand, SmoothCommand, computed::ArcCommand, computed::CloseCommand>;

  // MARK: - <shape()>

  // shape() = shape( <'fill-rule'>? from <coordinate-pair>, <shape-command>#)
  // https://drafts.csswg.org/css-shapes-2/#shape-function
  struct Shape
  {
    using CommandsType = CommaSeparated<SmallList<computed::ShapeCommand, 0>>;

    Maybe<computed::FillRule> FillRule;
    // FIXME: The spec says this should be a <coordinate-pair>, but the tests and some comments indicate it
    // has changed to position.
    computed::Position StartingPoint;
    CommandsType Commands;

    KRYS_NODISCARD bool operator==(const computed::Shape &) const noexcept = default;
  };

  using ShapeFunction = FunctionNotation<KeywordId::Shape, computed::Shape>;

  template <size_t I>
  const auto &get(const computed::Shape &value)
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

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::RelativeControlPoint>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::RelativeControlPoint &,
                                        const computed::RelativeControlPoint &) noexcept;

    KRYS_NODISCARD computed::RelativeControlPoint operator()(const computed::RelativeControlPoint &,
                                                             const computed::RelativeControlPoint &,
                                                             const BlendingContext &) noexcept;
  };

  template <>
  struct Blend<computed::AbsoluteControlPoint>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::AbsoluteControlPoint &,
                                        const computed::AbsoluteControlPoint &) noexcept;

    KRYS_NODISCARD computed::AbsoluteControlPoint operator()(const computed::AbsoluteControlPoint &,
                                                             const computed::AbsoluteControlPoint &,
                                                             const BlendingContext &) noexcept;
  };

  template <>
  struct Blend<computed::ArcCommand>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ArcCommand &, const computed::ArcCommand &) noexcept;

    KRYS_NODISCARD computed::ArcCommand operator()(const computed::ArcCommand &, const computed::ArcCommand &,
                                                   const BlendingContext &) noexcept;
  };

  template <>
  struct Blend<computed::Shape>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Shape &, const computed::Shape &) noexcept;

    KRYS_NODISCARD computed::Shape operator()(const computed::Shape &, const computed::Shape &,
                                              const BlendingContext &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct PathComputation<computed::Shape>
  {
    KRYS_NODISCARD web::Path operator()(const computed::Shape &, const RectF &, ZoomFactor) noexcept;
  };

  template <>
  struct WindRuleComputation<computed::Shape>
  {
    KRYS_NODISCARD WindRule operator()(const computed::Shape &) noexcept;
  };

  KRYS_NODISCARD bool CanBlendShapeWithPath(const computed::Shape &, const computed::Path &) noexcept;

  KRYS_NODISCARD Maybe<computed::Shape> MakeShapeFromPath(const computed::Path &) noexcept;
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
