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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Types/TypeList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/ColorDescriptors.hpp"
#include "Krystal.Web/Css/Color/Convert/ToColor.hpp"
#include "Krystal.Web/Css/Color/Convert/ToTypedColor.hpp"
#include "Krystal.Web/Css/Color/Specified/ChannelKeyword.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css::specified
{
  template <typename D>
  struct RelativeColorResolver
  {
    using Descriptor = D;

    Colour Origin;
    CSSColorParseTypeWithCalcAndSymbols<Descriptor> Components;
  };

  namespace detail_relative_color
  {
    template <typename Descriptor, typename ColorType>
    KRYS_NODISCARD SymbolTable CreateSymbolTable(const ColorType &originColorAsColorType) noexcept
    {
      auto originComponents = AsColourComponents(originColorAsColorType.Resolved());

      return SymbolTable {{std::get<0>(Descriptor::Components).Symbol, UnitType::Number,
                           originComponents[0] * std::get<0>(Descriptor::Components).SymbolMultiplier},
                          {std::get<1>(Descriptor::Components).Symbol, UnitType::Number,
                           originComponents[1] * std::get<1>(Descriptor::Components).SymbolMultiplier},
                          {std::get<2>(Descriptor::Components).Symbol, UnitType::Number,
                           originComponents[2] * std::get<2>(Descriptor::Components).SymbolMultiplier},
                          {std::get<3>(Descriptor::Components).Symbol, UnitType::Number,
                           originComponents[3] * std::get<3>(Descriptor::Components).SymbolMultiplier}};
    }

    /// @brief @p component, with the origin color's channel in place of a keyword for it.
    template <typename... Ts>
    KRYS_NODISCARD auto ResolveChannelKeyword(const Variant<Ts...> &component,
                                              const SymbolTable &symbolTable) noexcept
    {
      using Result = ApplyTypeList<MinusChannelKeyword<TypeList<Ts...>>, VariantOrSingle>;
      return krys::SwitchOn(
        component,
        [&](const ChannelKeyword &keyword) -> Result
        {
          // The parser only allows the keywords that are in the table.
          const auto channel = symbolTable.Get(keyword.Value);
          krys_assert(channel);
          return Number<> {channel->Value};
        },
        [](const auto &value) -> Result { return value; });
    }

    template <typename T>
    KRYS_NODISCARD auto ResolveChannelKeyword(const Maybe<T> &component,
                                              const SymbolTable &symbolTable) noexcept
    {
      using Result = Maybe<decltype(ResolveChannelKeyword(*component, symbolTable))>;
      return component ? Result {ResolveChannelKeyword(*component, symbolTable)} : Result {};
    }

    template <typename Descriptor>
    KRYS_NODISCARD CSSColorParseTypeWithCalc<Descriptor>
      ResolveChannelKeywords(const CSSColorParseTypeWithCalcAndSymbols<Descriptor> &components,
                             const SymbolTable &symbolTable) noexcept
    {
      return CSSColorParseTypeWithCalc<Descriptor> {
        ResolveChannelKeyword(std::get<0>(components), symbolTable),
        ResolveChannelKeyword(std::get<1>(components), symbolTable),
        ResolveChannelKeyword(std::get<2>(components), symbolTable),
        ResolveChannelKeyword(std::get<3>(components), symbolTable)};
    }
  }

  template <typename Descriptor>
  KRYS_NODISCARD Colour Resolve(const RelativeColorResolver<Descriptor> &relative,
                                const ToLengthConversionData &conversionData) noexcept
  {
    auto originColor = relative.Origin;
    auto originColorAsColorType = originColor.template ToColourTypeLossy<GetColorType<Descriptor>>();
    const auto symbolTable = detail_relative_color::CreateSymbolTable<Descriptor>(originColorAsColorType);

    // Replace the channel keywords, such as `r`, with the origin color's channels.
    auto componentsWithUnevaluatedCalc =
      detail_relative_color::ResolveChannelKeywords<Descriptor>(relative.Components, symbolTable);

    // Evaluated any calc values to their corresponding channel value.
    auto components = ConvertToComputed<StyleColorParseType<Descriptor>>(componentsWithUnevaluatedCalc,
                                                                         conversionData, symbolTable);

    // Normalize values into their numeric form, forming a validated typed color.
    auto typedColor = ConvertToTypedColor<Descriptor>(components, originColorAsColorType.Unresolved().Alpha);

    // Convert the validated typed color into a `Color`,
    return ConvertToColor<Descriptor, ColorFunctionForm::Relative>(typedColor);
  }

  // This resolve function should only be called if the components have been checked and don't require
  // conversion data to be resolved.
  template <typename Descriptor>
  KRYS_NODISCARD Colour
    ResolveNoConversionDataRequired(const RelativeColorResolver<Descriptor> &relative) noexcept
  {
    krys_debug_assert(!ComponentsRequireConversionData<Descriptor>(relative.Components));

    auto originColor = relative.Origin;
    auto originColorAsColorType = originColor.template ToColourTypeLossy<GetColorType<Descriptor>>();
    const auto symbolTable = detail_relative_color::CreateSymbolTable<Descriptor>(originColorAsColorType);

    // Replace the channel keywords, such as `r`, with the origin color's channels.
    auto componentsWithUnevaluatedCalc =
      detail_relative_color::ResolveChannelKeywords<Descriptor>(relative.Components, symbolTable);

    // Evaluated any calc values to their corresponding channel value.
    auto components = ConvertToComputed<StyleColorParseType<Descriptor>>(
      componentsWithUnevaluatedCalc, NoConversionDataRequiredTag {}, symbolTable);

    // Normalize values into their numeric form, forming a validated typed color.
    auto typedColor = ConvertToTypedColor<Descriptor>(components, originColorAsColorType.Unresolved().Alpha);

    // Convert the validated typed color into a `Color`,
    return ConvertToColor<Descriptor, ColorFunctionForm::Relative>(typedColor);
  }
}
