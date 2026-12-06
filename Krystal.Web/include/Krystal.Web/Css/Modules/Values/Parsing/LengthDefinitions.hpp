/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"

namespace krys::web::css
{
  struct LengthValidator
  {
    KRYS_NODISCARD constexpr static Maybe<LengthUnit> Validate(UnitType unitType, PropertyParserState &state,
                                                               PropertyParserOptions options) noexcept
    {
      if (unitType == UnitType::QuirkyEm
          && !IsUASheetBehavior(options.OverrideParserMode.value_or(state.Context.Mode)))
      {
        return null;
      }

      return ToUnit<LengthUnit>(unitType);
    }

    template <auto R, typename V>
    KRYS_NODISCARD static bool IsValid(LengthRaw<R, V> raw, PropertyParserOptions) noexcept
    {
      // Values other than 0 and +/-∞ are not supported for <length> numeric ranges currently.
      return IsValidNonCanonicalizableDimensionValue(raw);
    }

    KRYS_NODISCARD static bool ShouldAcceptUnitlessValue(double value, PropertyParserState &state,
                                                         PropertyParserOptions options) noexcept
    {
      if (!value && options.UnitlessZeroLength == AllowUnitlessZero::Yes)
      {
        return true;
      }

      auto mode = options.OverrideParserMode.value_or(state.Context.Mode);
      if (IsUnitlessValueParsingForcedForMode(mode))
      {
        return true;
      }

      return mode == ParserMode::HTMLQuirks && AcceptsQuirkyLength(state.CurrentProperty);
    }
  };

  template <Range R, typename V>
  struct ConsumerDefinition<css::specified::Length<R, V>>
  {
    using FunctionToken = FunctionConsumerForCalcValues<css::specified::Length<R, V>>;
    using DimensionToken = DimensionConsumer<css::specified::Length<R, V>, LengthValidator>;
    using NumberToken =
      NumberConsumerForUnitlessValues<css::specified::Length<R, V>, LengthValidator, LengthUnit::Px>;
  };
}
