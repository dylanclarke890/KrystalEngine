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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/IterationStatus.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Concepts.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"

namespace krys::web::style
{
  class BuilderState;
}

namespace krys::web::css::specified::calc
{
  class Value;
}

namespace krys::web::css
{
  struct ComputedStyleDependencies;
  struct NoConversionDataRequiredTag;
  class SymbolTable;
  class ToLengthConversionData;

  enum class Category : uint8;
}

namespace krys::web::css::specified
{
  // Type-erased helpers to allow for shared code.

  void UnevaluatedCalcRef(calc::Value *) noexcept;

  void UnevaluatedCalcDeref(calc::Value *) noexcept;

  // `UnevaluatedCalc` annotates a `calc::Value` with the raw value type that it
  // will be evaluated to, allowing the processing of calc in generic code.

  // Non-generic base type to allow code sharing and out-of-line definitions.
  struct UnevaluatedCalcBase
  {
  private:
    Ref<calc::Value> _calc;

  public:
    UnevaluatedCalcBase(calc::Value &) noexcept;

    UnevaluatedCalcBase(Ref<calc::Value> &&) noexcept;

    UnevaluatedCalcBase(const UnevaluatedCalcBase &) noexcept;

    UnevaluatedCalcBase(UnevaluatedCalcBase &&) noexcept;

    UnevaluatedCalcBase &operator=(const UnevaluatedCalcBase &) noexcept;

    UnevaluatedCalcBase &operator=(UnevaluatedCalcBase &&) noexcept;

    ~UnevaluatedCalcBase() noexcept;

    /// @brief The calc() tree. Calc values don't change once built, so holders share it with `ShareRef`.
    KRYS_NODISCARD calc::Value &Calc() const noexcept
    {
      return *_calc;
    }

    KRYS_NODISCARD calc::Value &LeakRef() noexcept;

    KRYS_NODISCARD bool RequiresConversionData() const noexcept;

    void SerialisationForCss(StringBuilder &, const SerialisationContext &) const noexcept;

    void CollectComputedStyleDependencies(ComputedStyleDependencies &) const noexcept;

    KRYS_NODISCARD UnevaluatedCalcBase SimplifyBase(const ToLengthConversionData &,
                                                    const SymbolTable &) const noexcept;

    KRYS_NODISCARD double Evaluate(Category, const style::BuilderState &) const noexcept;

    KRYS_NODISCARD double Evaluate(Category, const style::BuilderState &, const SymbolTable &) const noexcept;

    KRYS_NODISCARD double Evaluate(Category, const ToLengthConversionData &) const noexcept;

    KRYS_NODISCARD double Evaluate(Category, const ToLengthConversionData &,
                                   const SymbolTable &) const noexcept;

    KRYS_NODISCARD double Evaluate(Category, NoConversionDataRequiredTag) const noexcept;

    KRYS_NODISCARD double Evaluate(Category, NoConversionDataRequiredTag, const SymbolTable &) const noexcept;

    KRYS_NODISCARD bool Equal(const UnevaluatedCalcBase &) const noexcept;
  };

  template <NumericRaw RawType>
  struct UnevaluatedCalc : UnevaluatedCalcBase
  {
    using UnevaluatedCalcBase::UnevaluatedCalcBase;
    using UnevaluatedCalcBase::operator=;

    using Raw = RawType;
    using UnitType = typename Raw::UnitType;
    using UnitTraits = typename Raw::UnitTraits;
    using ResolvedValueType = typename Raw::ResolvedValueType;
    constexpr static auto Range = Raw::Range;
    constexpr static auto Category = Raw::Category;

    KRYS_NODISCARD bool operator==(const UnevaluatedCalc &other) const noexcept
    {
      return UnevaluatedCalcBase::Equal(static_cast<const UnevaluatedCalcBase &>(other));
    }

    KRYS_NODISCARD UnevaluatedCalc Simplify(const ToLengthConversionData &conversionData,
                                            const SymbolTable &symbolTable) const noexcept
    {
      return static_cast<UnevaluatedCalc>(SimplifyBase(conversionData, symbolTable));
    }
  };
}

namespace krys::web::css
{
  // MARK: - Requires Conversion Data

  template <css::specified::Calc T>
  KRYS_NODISCARD bool RequiresConversionData(const T &unevaluatedCalc) noexcept
  {
    return unevaluatedCalc.RequiresConversionData();
  }

  template <typename T>
  requires(!css::specified::Numeric<T> && !css::specified::Calc<T>)
  KRYS_NODISCARD bool RequiresConversionData(const T &) noexcept
  {
    return false;
  }

  // Declared before the Variant and Maybe overloads, which name it, and with the generic one excluding
  // numerics so that no translation unit instantiates a numeric through the generic overload instead.
  KRYS_NODISCARD inline bool RequiresConversionData(const css::specified::Numeric auto &primitive) noexcept
  {
    return krys::SwitchOn(primitive, [&](const auto &value) { return RequiresConversionData(value); });
  }

  template <typename... Ts>
  KRYS_NODISCARD bool RequiresConversionData(const Variant<Ts...> &component) noexcept
  {
    return krys::SwitchOn(component, [&](const auto &alternative) -> bool
                          { return RequiresConversionData(alternative); });
  }

  template <typename T>
  KRYS_NODISCARD bool RequiresConversionData(const Maybe<T> &component) noexcept
  {
    return component && RequiresConversionData(*component);
  }

  // MARK: - Is UnevaluatedCalc

  template <typename T>
  requires(!css::specified::Numeric<T>)
  KRYS_NODISCARD constexpr bool IsUnevaluatedCalc(const T &) noexcept
  {
    return css::specified::Calc<T>;
  }

  // As with RequiresConversionData, declared here so that no numeric is instantiated through the generic
  // overload.
  KRYS_NODISCARD inline bool IsUnevaluatedCalc(const css::specified::Numeric auto &value) noexcept
  {
    return krys::SwitchOn(value, [&](const auto &alternative) { return IsUnevaluatedCalc(alternative); });
  }

  template <typename... Ts>
  KRYS_NODISCARD constexpr bool IsUnevaluatedCalc(const Variant<Ts...> &component) noexcept
  {
    return krys::SwitchOn(component,
                          [&](const auto &alternative) -> bool { return IsUnevaluatedCalc(alternative); });
  }

  template <typename T>
  KRYS_NODISCARD constexpr bool IsUnevaluatedCalc(const Maybe<T> &component) noexcept
  {
    return component && IsUnevaluatedCalc(*component);
  }

  // MARK: Simplify

  template <css::specified::Calc T>
  KRYS_NODISCARD T SimplifyUnevaluatedCalc(const T &unevaluatedCalc,
                                           const ToLengthConversionData &conversionData,
                                           const SymbolTable &symbolTable) noexcept
  {
    return unevaluatedCalc.Simplify(conversionData, symbolTable);
  }

  template <typename T>
  KRYS_NODISCARD T SimplifyUnevaluatedCalc(const T &component, const ToLengthConversionData &,
                                           const SymbolTable &) noexcept
  {
    return component;
  }

  template <typename... Ts>
  KRYS_NODISCARD Variant<Ts...> SimplifyUnevaluatedCalc(const Variant<Ts...> &component,
                                                        const ToLengthConversionData &conversionData,
                                                        const SymbolTable &symbolTable) noexcept
  {
    return krys::SwitchOn(component, [&](const auto &alternative) -> Variant<Ts...>
                          { return SimplifyUnevaluatedCalc(alternative, conversionData, symbolTable); });
  }

  template <typename T>
  KRYS_NODISCARD Maybe<T> SimplifyUnevaluatedCalc(const Maybe<T> &component,
                                                  const ToLengthConversionData &conversionData,
                                                  const SymbolTable &symbolTable) noexcept
  {
    if (!component)
    {
      return null;
    }

    return SimplifyUnevaluatedCalc(*component, conversionData, symbolTable);
  }
}

namespace krys::web::css
{
  // MARK: - Serialisation

  template <css::specified::Calc T>
  struct Serialiser<T>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context, const T &value) noexcept
    {
      value.SerialisationForCss(builder, context);
    }
  };
}

namespace krys::web::css
{
  // MARK: - Computed Style Dependencies

  template <css::specified::Calc T>
  struct ComputedStyleDependenciesCollector<T>
  {
    void operator()(ComputedStyleDependencies &dependencies, const T &value) noexcept
    {
      value.CollectComputedStyleDependencies(dependencies);
    }
  };
}

namespace krys::web::css
{
  // MARK: - Value Visitation

  template <css::specified::Calc T>
  struct ValueChildrenVisitor<T>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &, const T &) noexcept
    {
      return IterationStatus::Continue;
    }
  };
}
