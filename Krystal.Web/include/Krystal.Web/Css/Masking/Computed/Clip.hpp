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

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::specified
{
  struct Clip;
}

namespace krys::web::css::computed
{
  // <clip-edge> = <length> | auto
  struct ClipEdge : css::ValueOrKeyword<css::computed::Length<>, css::keywords::Auto>
  {
    using Base::Base;
    using Length = typename Base::Value;

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return IsKeyword();
    }

    KRYS_NODISCARD bool IsLength() const noexcept
    {
      return IsValue();
    }

    KRYS_NODISCARD Maybe<Length> TryLength() const noexcept
    {
      return TryValue();
    }
  };

  // <rect()> = rect( <clip-edge> , <clip-edge> , <clip-edge> , <clip-edge> )
  struct ClipRect
  {
    css::FunctionNotation<css::ValueId::Rect, css::CommaSeparated<RectEdges<ClipEdge>>> Value;

    ClipRect(css::keywords::Auto keyword) noexcept
        : Value {css::CommaSeparated<RectEdges<ClipEdge>> {RectEdges<ClipEdge> {ClipEdge {keyword}}}}
    {
    }

    template <typename T>
    ClipRect(T top, T right, T bottom, T left) noexcept
        : Value {css::CommaSeparated<RectEdges<ClipEdge>> {krys::move(top), krys::move(right),
                                                           krys::move(bottom), krys::move(left)}}
    {
    }

    KRYS_NODISCARD bool IsAllAuto() const noexcept
    {
      return (*Value)->AllOf([](auto &side) { return side.IsAuto(); });
    }

    KRYS_NODISCARD bool IsAnyAuto() const noexcept
    {
      return (*Value)->AnyOf([](auto &side) { return side.IsAuto(); });
    }

    KRYS_NODISCARD bool operator==(const ClipRect &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ClipRect, Value);

  // <'clip'> = <rect()> | auto
  // https://drafts.csswg.org/css-masking-1/#propdef-clip
  struct Clip
  {
    Clip(css::keywords::Auto) noexcept
    {
    }

    Clip(const ClipRect &rect) noexcept : _value {rect}
    {
    }

    Clip(ClipRect &&rect) noexcept : _value {krys::move(rect)}
    {
    }

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return !_value;
    }

    KRYS_NODISCARD bool IsRect() const noexcept
    {
      return !IsAuto();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsAuto() || _value->IsAllAuto())
      {
        return visitor(css::keywords::Auto {});
      }
      return visitor(*_value);
    }

    KRYS_NODISCARD bool operator==(const Clip &) const noexcept = default;

  private:
    friend struct css::traits::Blend<Clip>;

    Maybe<ClipRect> _value;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::Clip>
  {
    KRYS_NODISCARD computed::Clip operator()(const specified::Clip &,
                                             const css::StyleBuilderState &) noexcept;
  };

  template <>
  struct Blend<computed::Clip>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Clip &, const computed::Clip &) noexcept;

    KRYS_NODISCARD static bool RequiresInterpolationForAccumulativeIteration(const computed::Clip &,
                                                                             const computed::Clip &) noexcept;

    KRYS_NODISCARD computed::Clip operator()(const computed::Clip &, const computed::Clip &,
                                             const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::ClipRect);
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ClipEdge);
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Clip);
