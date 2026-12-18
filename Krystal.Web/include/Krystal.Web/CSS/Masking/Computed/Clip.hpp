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
#include "Krystal.Web/CSS/Values/Computed/FunctionNotation.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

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
  struct Clip;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-masking-1/#funcdef-clip-rect
  struct ClipEdge : ValueOrKeyword<computed::Length<>, keywords::Auto>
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

  /// @see https://drafts.csswg.org/css-masking-1/#funcdef-clip-rect
  struct ClipRect
  {
    FunctionNotation<KeywordId::Rect, CommaSeparated<RectEdges<ClipEdge>>> Value;

    ClipRect(keywords::Auto keyword) noexcept
        : Value {CommaSeparated<RectEdges<ClipEdge>> {RectEdges<ClipEdge> {ClipEdge {keyword}}}}
    {
    }

    template <typename T>
    ClipRect(T top, T right, T bottom, T left) noexcept
        : Value {CommaSeparated<RectEdges<ClipEdge>> {krys::move(top), krys::move(right), krys::move(bottom),
                                                      krys::move(left)}}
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

  /// @see https://drafts.csswg.org/css-masking-1/#propdef-clip
  struct Clip
  {
    Clip(keywords::Auto) noexcept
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
        return visitor(keywords::Auto {});
      }
      return visitor(*_value);
    }

    KRYS_NODISCARD bool operator==(const Clip &) const noexcept = default;

  private:
    friend struct traits::Blend<Clip>;

    Maybe<ClipRect> _value;
  };

  KRYS_NODISCARD inline Clip InitialClip() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::Clip>
  {
    KRYS_NODISCARD computed::Clip operator()(const specified::Clip &, const ComputationContext &) noexcept;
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

  template <>
  struct Shape<computed::ClipRect> : TupleShape<&computed::ClipRect::Value>
  {
  };

  template <>
  struct Shape<computed::Clip> : VariantShape
  {
  };
}
