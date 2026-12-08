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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css
{
  enum class NumericKind : uint8;
}

namespace krys::web::css::specified::calc
{
  struct Tree;
}

namespace krys::web::css::computed::calc
{
  struct Tree;

  struct ToSpecifiedOptions
  {
    /// @brief The context in which the conversion is taking place.
    css::NumericKind Kind;

    /// @brief The allowed numeric range for the calculated result.
    css::NumericRange Range;

    /// @brief The RenderStyle the Tree is from, for zoom calculations.
    const RenderStyle &Style;
  };

  struct ToComputedOptions
  {
    /// @brief The context in which the conversion is taking place.
    css::NumericKind Kind;

    /// @brief The allowed numeric range for the calculated result.
    css::NumericRange Range;

    /// @brief Contains information needed to convert length units into their canonical forms.
    Maybe<css::ToLengthConversionData> ConversionData;

    /// @brief Contains information needed to convert unresolved symbols into numeric values.
    css::SymbolTable SymbolTable;
  };

  /// @brief Converts from `css::computed::calc::Tree` to `css::specified::calc::Tree`.
  KRYS_NODISCARD css::specified::calc::Tree ToSpecified(const Tree &, const ToSpecifiedOptions &) noexcept;

  /// @brief Converts from `css::specified::calc::Tree` to `css::computed::calc::Tree`.
  KRYS_NODISCARD Tree ToComputed(const css::specified::calc::Tree &, const ToComputedOptions &) noexcept;
}
