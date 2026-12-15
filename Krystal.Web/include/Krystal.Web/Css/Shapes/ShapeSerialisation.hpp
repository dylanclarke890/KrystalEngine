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

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Borders/BorderRadiusSerialisation.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/FillRule.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/ArcSize.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/ArcSweep.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include <tuple>

/// @file
/// @brief The text of the basic shapes. A shape's specified and computed types have the same members, so one
/// serialiser does both.

namespace krys::web::css::specified
{
  struct AbsoluteControlPoint;
  struct Circle;
  struct Ellipse;
  struct Inset;
  struct Polygon;
  struct RelativeControlPoint;
  struct Shape;
}

namespace krys::web::css::computed
{
  struct AbsoluteControlPoint;
  struct Circle;
  struct Ellipse;
  struct Inset;
  struct Polygon;
  struct RelativeControlPoint;
  struct Shape;
}

namespace krys::web::css
{
  namespace detail
  {
    /// @brief Whether @p radius is the default, and so left out.
    template <typename TExtent, typename T>
    KRYS_NODISCARD bool IsDefaultShapeRadius(const T &radius) noexcept
    {
      // FIXME: The spec says that `farthest-corner` should be the default, but this does not match the tests.
      return krys::SwitchOn(
        radius, [](const TExtent &extent) { return extent == TExtent::ClosestSide; },
        [](const auto &) { return false; });
    }

    /// @brief Appends `at <position>`, after a space if it follows a radius.
    template <typename T, typename... TContext>
    void SerialiseShapePosition(StringBuilder &builder, const T &position, bool followsRadius,
                                const TContext &...context) noexcept
    {
      if (position)
      {
        // FIXME: To match other serialization of Percentage, this should not serialize if equal to the
        // default value of 50% 50%, but this does not match the tests.
        builder.Append(followsRadius ? u8" at " : u8"at ");
        Serialise(builder, *position, context...);
      }
    }
  }
}

namespace krys::web::css::traits
{
  template <TupleLike T>
  requires SameAsAnyOf<T, specified::Circle, computed::Circle>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      // <circle()> = circle( <radial-size>? [ at <position> ]? )
      const bool hasRadius = !detail::IsDefaultShapeRadius<typename T::Extent>(value.Radius);
      if (hasRadius)
      {
        css::Serialise(builder, value.Radius, context...);
      }
      detail::SerialiseShapePosition(builder, value.Position, hasRadius, context...);
    }
  };

  template <TupleLike T>
  requires SameAsAnyOf<T, specified::Ellipse, computed::Ellipse>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      // <ellipse()> = ellipse( <radial-size>? [ at <position> ]? )
      const bool hasRadii = !detail::IsDefaultShapeRadius<typename T::Extent>(GetPart<0>(value.Radii))
                            || !detail::IsDefaultShapeRadius<typename T::Extent>(GetPart<1>(value.Radii));
      if (hasRadii)
      {
        css::Serialise(builder, value.Radii, context...);
      }
      detail::SerialiseShapePosition(builder, value.Position, hasRadii, context...);
    }
  };

  template <TupleLike T>
  requires SameAsAnyOf<T, specified::Inset, computed::Inset>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      // <inset()> = inset( <length-percentage>{1,4} [ round <'border-radius'> ]? )
      css::Serialise(builder, value.Insets, context...);
      SerialiseRound(builder, value.Radii, context...);
    }
  };

  template <TupleLike T>
  requires SameAsAnyOf<T, specified::Polygon, computed::Polygon>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      // <polygon()> = polygon( <'fill-rule'>? [ round <length> ]? ,
      //                        [<length-percentage> <length-percentage>]# )

      // FIXME: Add support the "round" clause.

      if (value.FillRule && css::ToKeywordId(*value.FillRule) == KeywordId::Evenodd)
      {
        css::Serialise(builder, *value.FillRule);
        builder.Append(u8", ");
      }
      css::Serialise(builder, value.Vertices, context...);
    }
  };

  template <TupleLike T>
  requires SameAsAnyOf<T, specified::Shape, computed::Shape>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      // shape() = shape( <'fill-rule'>? from <coordinate-pair>, <shape-command>#)
      if (value.FillRule && css::ToKeywordId(*value.FillRule) != KeywordId::Nonzero)
      {
        css::Serialise(builder, *value.FillRule);
        builder.Append(u8" ");
      }
      builder.Append(u8"from ");
      css::Serialise(builder, value.StartingPoint, context...);
      builder.Append(u8", ");
      css::Serialise(builder, value.Commands, context...);
    }
  };

  /// @brief A `<shape-command>`: its name, then what it draws to or by.
  /// @see https://drafts.csswg.org/css-shapes-2/#typedef-shape-command

  /// @brief Whether @p sweep is `ccw`, which serialisation leaves out.
  KRYS_NODISCARD constexpr bool IsDefaultArcSweep(computed::ArcSweep sweep) noexcept
  {
    return sweep == computed::ArcSweep::Ccw;
  }

  template <VariantLike T>
  KRYS_NODISCARD constexpr bool IsDefaultArcSweep(const T &sweep) noexcept
  {
    return HoldsAlternative<keywords::Ccw>(sweep);
  }

  /// @brief Whether @p size is `small`, which serialisation leaves out.
  KRYS_NODISCARD constexpr bool IsDefaultArcSize(computed::ArcSize size) noexcept
  {
    return size == computed::ArcSize::Small;
  }

  template <VariantLike T>
  KRYS_NODISCARD constexpr bool IsDefaultArcSize(const T &size) noexcept
  {
    return HoldsAlternative<keywords::Small>(size);
  }

  template <TupleLike T>
  requires requires(const T &value) {
    T::Name;
    value.ToBy;
  }
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      builder.Append(ToLower(T::Name));
      builder.Append(u8" ");
      css::Serialise(builder, value.ToBy, context...);

      // <arc-command> = arc [to <position>] | [by <coordinate-pair>] of <length-percentage>{1,2}
      //                     [<arc-sweep>? || <arc-size>? || [rotate <angle>]?]
      if constexpr (requires { value.ArcSweep; })
      {
        builder.Append(u8" of ");
        css::Serialise(builder, value.Size, context...);
        if (!IsDefaultArcSweep(value.ArcSweep))
        {
          builder.Append(u8" ");
          css::Serialise(builder, value.ArcSweep);
        }
        if (!IsDefaultArcSize(value.ArcSize))
        {
          builder.Append(u8" ");
          css::Serialise(builder, value.ArcSize);
        }
        if (value.Rotation != 0_css_deg)
        {
          builder.Append(u8" rotate ");
          css::Serialise(builder, value.Rotation, context...);
        }
      }
    }
  };

  /// @brief What a `<shape-command>` draws to or by, with the control points of a curve.
  template <TupleLike T>
  requires requires(const T &value) {
    T::Affinity;
    value.Offset;
  }
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      css::Serialise(builder, T::Affinity);
      builder.Append(u8" ");
      css::Serialise(builder, value.Offset, context...);

      if constexpr (requires { value.ControlPoint1; })
      {
        builder.Append(u8" with ");
        css::Serialise(builder, value.ControlPoint1, context...);
        if (value.ControlPoint2)
        {
          builder.Append(u8" / ");
          css::Serialise(builder, *value.ControlPoint2, context...);
        }
      }
      else if constexpr (requires { value.ControlPoint; })
      {
        if (value.ControlPoint)
        {
          builder.Append(u8" with ");
          css::Serialise(builder, *value.ControlPoint, context...);
        }
      }
    }
  };

  /// @brief A curve's control point, and what it's from.
  template <TupleLike T>
  requires SameAsAnyOf<T, specified::RelativeControlPoint, specified::AbsoluteControlPoint,
                       computed::RelativeControlPoint, computed::AbsoluteControlPoint>
  struct Serialise<T>
  {
    template <typename... TContext>
    void operator()(StringBuilder &builder, const T &value, const TContext &...context) noexcept
    {
      css::Serialise(builder, value.Offset, context...);
      if (value.Anchor)
      {
        builder.Append(u8" from ");
        css::Serialise(builder, *value.Anchor);
      }
    }
  };
}
