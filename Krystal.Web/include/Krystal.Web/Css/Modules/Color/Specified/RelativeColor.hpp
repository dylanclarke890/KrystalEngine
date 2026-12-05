/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Color/PlatformColorResolutionState.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/RelativeColorResolver.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesEvaluateCalc.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css::specified
{
  template <typename Descriptor, size_t Index>
  using RelativeColorComponent = GetCSSColorParseTypeWithCalcAndSymbolsComponentResult<Descriptor, Index>;

  template <typename D>
  struct RelativeColor
  {
    using Descriptor = D;

    css::specified::Color Origin;
    CSSColorParseTypeWithCalcAndSymbols<Descriptor> Components;

    KRYS_NODISCARD bool operator==(const RelativeColor<Descriptor> &) const noexcept = default;
  };

  template <typename Descriptor>
  KRYS_NODISCARD auto
    SimplifyUnevaluatedCalc(const CSSColorParseTypeWithCalcAndSymbols<Descriptor> &components,
                            const ToLengthConversionData &conversionData,
                            const SymbolTable &symbolTable) noexcept
    -> CSSColorParseTypeWithCalcAndSymbols<Descriptor>
  {
    return CSSColorParseTypeWithCalcAndSymbols<Descriptor> {
      SimplifyUnevaluatedCalc(std::get<0>(components), conversionData, symbolTable),
      SimplifyUnevaluatedCalc(std::get<1>(components), conversionData, symbolTable),
      SimplifyUnevaluatedCalc(std::get<2>(components), conversionData, symbolTable),
      SimplifyUnevaluatedCalc(std::get<3>(components), conversionData, symbolTable)};
  }

  template <typename Descriptor>
  KRYS_NODISCARD Colour CreateColor(const RelativeColor<Descriptor> &unresolved,
                                    PlatformColorResolutionState &state) noexcept
  {
    PlatformColorResolutionStateNester nester {state};

    auto origin = CreateColor(unresolved.Origin, state);
    if (!origin.IsValid())
    {
      return {};
    }

    auto resolver =
      RelativeColorResolver<Descriptor> {.Origin = krys::move(origin), .Components = unresolved.Components};

    if (state.ConversionData)
    {
      return Resolve(krys::move(resolver), *state.ConversionData);
    }

    if (!ComponentsRequireConversionData<Descriptor>(resolver.Components))
    {
      return ResolveNoConversionDataRequired(krys::move(resolver));
    }

    return {};
  }

  template <typename Descriptor>
  KRYS_NODISCARD bool ContainsColorSchemeDependentColor(const RelativeColor<Descriptor> &unresolved) noexcept
  {
    return ContainsColorSchemeDependentColor(unresolved.Origin);
  }

  template <typename Descriptor>
  KRYS_NODISCARD bool ContainsCurrentColor(const RelativeColor<Descriptor> &unresolved) noexcept
  {
    return ContainsCurrentColor(unresolved.Origin);
  }
}

namespace krys::web::css
{
  template <typename D>
  struct Serialiser<specified::RelativeColor<D>>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::RelativeColor<D> &value) noexcept
    {
      if constexpr (D::UsesColorFunctionForSerialisation)
      {
        builder.Append(u8"color(from ");
        Serialise(builder, context, value.Origin);
        builder.Append(u8' ');
        builder.Append(CssName(ColourSpaceFor<typename D::ColorType>));
      }
      else
      {
        builder.Append(D::SerialisationFunctionName);
        builder.Append(u8"(from ");
        Serialise(builder, context, value.Origin);
      }

      const auto &[c1, c2, c3, alpha] = value.Components;

      builder.Append(u8' ');
      Serialise(builder, context, c1);
      builder.Append(u8' ');
      Serialise(builder, context, c2);
      builder.Append(u8' ');
      Serialise(builder, context, c3);

      if (alpha)
      {
        builder.Append(u8" / ");
        Serialise(builder, context, *alpha);
      }

      builder.Append(u8')');
    }
  };

  template <typename D>
  struct ComputedStyleDependenciesCollector<specified::RelativeColor<D>>
  {
    void operator()(ComputedStyleDependencies &dependencies,
                    const specified::RelativeColor<D> &value) noexcept
    {
      CollectComputedStyleDependencies(dependencies, value.Origin);
      CollectComputedStyleDependencies(dependencies, std::get<0>(value.Components));
      CollectComputedStyleDependencies(dependencies, std::get<1>(value.Components));
      CollectComputedStyleDependencies(dependencies, std::get<2>(value.Components));
      CollectComputedStyleDependencies(dependencies, std::get<3>(value.Components));
    }
  };

  template <typename D>
  struct ValueChildrenVisitor<specified::RelativeColor<D>>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
                               const specified::RelativeColor<D> &value) noexcept
    {
      if (VisitValueChildren(func, value.Origin) == IterationStatus::Done)
      {
        return IterationStatus::Done;
      }
      if (VisitValueChildren(func, std::get<0>(value.Components)) == IterationStatus::Done)
      {
        return IterationStatus::Done;
      }
      if (VisitValueChildren(func, std::get<1>(value.Components)) == IterationStatus::Done)
      {
        return IterationStatus::Done;
      }
      if (VisitValueChildren(func, std::get<2>(value.Components)) == IterationStatus::Done)
      {
        return IterationStatus::Done;
      }
      if (VisitValueChildren(func, std::get<3>(value.Components)) == IterationStatus::Done)
      {
        return IterationStatus::Done;
      }
      return IterationStatus::Continue;
    }
  };
}
