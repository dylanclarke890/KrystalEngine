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
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Computed/Position.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css::specified
{
  struct TransformOrigin;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-transforms-1/#propdef-transform-origin
  struct TransformOrigin
  {
    computed::PositionX X;
    computed::PositionY Y;
    computed::Length<> Z {0.0f};

    KRYS_NODISCARD computed::Position XY() const noexcept
    {
      return {X, Y};
    }

    KRYS_NODISCARD bool operator==(const TransformOrigin &) const noexcept = default;
  };

  KRYS_NODISCARD inline TransformOrigin InitialTransformOrigin() noexcept
  {
    using namespace css::literals;
    return {50_css_percentage, 50_css_percentage};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::TransformOrigin>
      : TupleShape<&computed::TransformOrigin::X, &computed::TransformOrigin::Y,
                   &computed::TransformOrigin::Z>
  {
  };

  template <>
  struct Serialise<computed::TransformOrigin> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct ToComputed<computed::TransformOrigin>
  {
    KRYS_NODISCARD computed::TransformOrigin operator()(const specified::TransformOrigin &,
                                                        const ComputationContext &) noexcept;
  };
}
