/*
 * Copyright (C) 2017 Igalia S.L.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Grid/Computed/GridPosition.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridLine.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  namespace
  {
    Maybe<int> maxPositionForTesting;
    constexpr int GridMaxPosition = 1'000'000;

    KRYS_NODISCARD int ClampGridIntegerPosition(int integerPosition) noexcept
    {
      return ClampTo(integerPosition, css::computed::GridPosition::Min(), css::computed::GridPosition::Max());
    }
  }

  // MARK: - Conversion
  css::computed::GridPosition
    CSSValueConversion<css::computed::GridPosition>::operator()(BuilderState &state,
                                                                const css::Value &value) noexcept
  {
    using css::computed::GridPosition;
    auto line = css::SpecifiedFrom<css::specified::GridLine>(value);
    if (!line)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Auto {};
    }

    auto nameOrNull = [](const Maybe<css::CustomIdentifier> &name)
    {
      return name ? *name : css::CustomIdentifier {null};
    };
    return krys::SwitchOn(
      *line, [](css::keywords::Auto keyword) -> GridPosition { return keyword; },
      [](const css::CustomIdentifier &name) -> GridPosition { return name; },
      [&](const css::specified::GridLineNumber &number) -> GridPosition
      {
        return GridPosition::Explicit {{ConvertToStyle(number.Number, state).Value}, nameOrNull(number.Name)};
      },
      [&](const css::specified::GridLineSpan &span) -> GridPosition
      {
        auto number = span.Number ? ConvertToStyle(*span.Number, state).Value : 1;
        return GridPosition::Span {{number > 0 ? number : 1}, nameOrNull(span.Name)};
      });
  }
}

namespace krys::web::css::computed
{
  GridPosition::GridPosition(Explicit explicitPosition) noexcept
      : _type {GridPositionType::Explicit},
        _integerPosition {style::ClampGridIntegerPosition(explicitPosition.Position.Value)},
        _namedGridLine {krys::move(explicitPosition.Name)}
  {
  }

  GridPosition::GridPosition(Span spanPosition) noexcept
      : _type {GridPositionType::Span},
        _integerPosition {style::ClampGridIntegerPosition(spanPosition.Position.Value)},
        _namedGridLine {krys::move(spanPosition.Name)}
  {
  }

  GridPosition::GridPosition(css::CustomIdentifier namedGridAreaPosition) noexcept
      : _type {GridPositionType::NamedGridArea}, _namedGridLine {krys::move(namedGridAreaPosition)}
  {
  }

  int GridPosition::ExplicitPosition() const noexcept
  {
    krys_debug_assert(_type == GridPositionType::Explicit);
    return _integerPosition;
  }

  int GridPosition::SpanPosition() const noexcept
  {
    krys_debug_assert(_type == GridPositionType::Span);
    return _integerPosition;
  }

  CSSOMString GridPosition::NamedGridLine() const noexcept
  {
    krys_debug_assert(_type == GridPositionType::Explicit || _type == GridPositionType::Span
                      || _type == GridPositionType::NamedGridArea);
    return _namedGridLine.Value.ToString();
  }

  int GridPosition::Max() noexcept
  {
    return style::maxPositionForTesting.value_or(style::GridMaxPosition);
  }

  int GridPosition::Min() noexcept
  {
    return -Max();
  }

  void GridPosition::SetMaxPositionForTesting(unsigned maxPosition) noexcept
  {
    style::maxPositionForTesting = static_cast<int>(maxPosition);
  }
}
