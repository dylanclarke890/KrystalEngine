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

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/ColourTypes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/TypeList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesEvaluateCalc.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSymbolReplacement.hpp"

namespace krys::web::css
{
  enum class ColorFunctionSyntax
  {
    Legacy,
    Modern,
  };

  enum class ColorFunctionForm
  {
    Relative,
    Absolute,
  };

  template <typename... Ts>
  struct ColorComponent
  {
    using ResultTypeList = TypeList<Ts...>;
    using Result = ApplyTypeList<ResultTypeList, VariantOrSingle>;

    /// @brief Symbol used to represent component for relative color form.
    ValueId Symbol;

    /// @brief The range parsed <number> and <percentage> values are clamped to after a multiplier has been
    /// applied.
    double Min = -std::numeric_limits<double>::infinity();
    double Max = std::numeric_limits<double>::infinity();

    /// @brief The value parsed <number> values are multiplied by for normalization to typed-color value.
    double NumberMultiplier = 1.0;

    /// @brief The value parsed <percentage> values are multiplied by for normalization to <number>.
    double PercentMultiplier = 1.0 / 100.0;

    /// @brief Value the corresponding origin color component is multiplied by for use as a symbol for
    /// relative color form.
    double SymbolMultiplier = 1.0;

    /// @brief Component type for normalization. Angles get normalized using modular arithmetic, numbers get
    /// normalized using clamping.
    ColourComponentType Type = ColourComponentType::Number;
  };

  /// @brief e.g. for GetComponent<ColorRGBFunction<SRGB<float>>, 2> ->
  /// ColorComponent<css::Percentage<>, css::Number<>, keywords::None>
  template <typename Descriptor, size_t Index>
  using GetComponent = decay_t<decltype(std::get<Index>(Descriptor::Components))>;

  /// @brief e.g. for GetComponentResult<ColorRGBFunction<SRGB<float>>, 2>
  /// -> Variant<css::Percentage<>, css::Number<>, keywords::None>
  template <typename Descriptor, size_t Index>
  using GetComponentResult = typename GetComponent<Descriptor, Index>::Result;

  /// @brief e.g. for GetComponentResultTypeList<ColorRGBFunction<SRGB<float>>, 2>
  /// -> TypeList<css::Percentage<>, css::Number<>, keywords::None>
  template <typename Descriptor, size_t Index>
  using GetComponentResultTypeList = typename GetComponent<Descriptor, Index>::ResultTypeList;

  /// @brief e.g. for GetColorType<ColorRGBFunction<SRGB<float>>> -> SRGB<float>
  template <typename Descriptor>
  using GetColorType = typename Descriptor::ColorType;

  /// @brief e.g. for GetColorType<ColorRGBFunction<T>> -> typename SRGB<float>::ComponentType -> float
  template <typename Descriptor>
  using GetColorTypeComponentType = typename GetColorType<Descriptor>::ComponentType;

  // MARK: Style resolved parse type (components are Variants with Style namespaced primitives)

  // e.g. for GetStyleColorParseTypeComponentTypeList<ColorRGBFunction<SRGB<float>>, 2> ->
  // TypeList<style::Percentage, style::Number, keywords::None>
  template <typename Descriptor, size_t Index>
  using GetStyleColorParseTypeComponentTypeList =
    TransformTypeList<typename GetComponent<Descriptor, Index>::ResultTypeList, style::ToStyleMapping>;

  /// @brief e.g. for GetStyleColorParseTypeComponentResult<ColorRGBFunction<SRGB<float>>, 2>
  /// -> Variant<style::Percentage, style::Number, keywords::None>
  template <typename Descriptor, size_t Index>
  using GetStyleColorParseTypeComponentResult =
    ApplyTypeList<GetStyleColorParseTypeComponentTypeList<Descriptor, Index>, VariantOrSingle>;

  /// @brief e.g. for StyleColorParseType<ColorRGBFunction<T>> ->
  /// std::tuple<Variant<style::Percentage, style::Number, keywords::None>, ...>
  template <typename Descriptor>
  using StyleColorParseType = std::tuple<GetStyleColorParseTypeComponentResult<Descriptor, 0>,
                                         GetStyleColorParseTypeComponentResult<Descriptor, 1>,
                                         GetStyleColorParseTypeComponentResult<Descriptor, 2>,
                                         Maybe<GetStyleColorParseTypeComponentResult<Descriptor, 3>>>;

  template <typename Descriptor>
  KRYS_NODISCARD constexpr bool
    ComponentsContainsUnevaluatedCalc(const StyleColorParseType<Descriptor> &) noexcept
  {
    return false;
  }

  template <typename Descriptor>
  KRYS_NODISCARD constexpr bool
    ComponentsRequireConversionData(const StyleColorParseType<Descriptor> &) noexcept
  {
    return false;
  }

  // MARK: CSS absolute color parse type (components are Variants with CSS namespaced primitive, but no symbol
  // values)

  /// @brief e.g. for GetCSSColorParseTypeWithCalcComponentTypeList<ColorRGBFunction<SRGB<float>>, 2> ->
  /// TypeList<css::Percentage<>, css::Number<>, keywords::None>
  template <typename Descriptor, size_t Index>
  using GetCSSColorParseTypeWithCalcComponentTypeList =
    typename GetComponent<Descriptor, Index>::ResultTypeList;

  /// @brief e.g. for GetCSSColorParseTypeWithCalcComponentResult<ColorRGBFunction<SRGB<float>>, 2>
  /// -> Variant<css::Percentage<>, css::Number<>, keywords::None>
  template <typename Descriptor, size_t Index>
  using GetCSSColorParseTypeWithCalcComponentResult =
    ApplyTypeList<GetCSSColorParseTypeWithCalcComponentTypeList<Descriptor, Index>, VariantOrSingle>;

  /// @brief e.g. for CSSColorParseTypeWithCalc<ColorRGBFunction<T>>
  /// -> std::tuple<Variant<css::Percentage<>, css::Number<>, keywords::None>, ...>
  template <typename Descriptor>
  using CSSColorParseTypeWithCalc =
    std::tuple<GetCSSColorParseTypeWithCalcComponentResult<Descriptor, 0>,
               GetCSSColorParseTypeWithCalcComponentResult<Descriptor, 1>,
               GetCSSColorParseTypeWithCalcComponentResult<Descriptor, 2>,
               Maybe<GetCSSColorParseTypeWithCalcComponentResult<Descriptor, 3>>>;

  template <typename Descriptor>
  KRYS_NODISCARD bool
    ComponentsContainsUnevaluatedCalc(const CSSColorParseTypeWithCalc<Descriptor> &components) noexcept
  {
    return IsUnevaluatedCalc(std::get<0>(components)) || IsUnevaluatedCalc(std::get<1>(components))
           || IsUnevaluatedCalc(std::get<2>(components)) || IsUnevaluatedCalc(std::get<3>(components));
  }

  template <typename Descriptor>
  KRYS_NODISCARD bool
    ComponentsRequireConversionData(const CSSColorParseTypeWithCalc<Descriptor> &components) noexcept
  {
    return RequiresConversionData(std::get<0>(components)) || RequiresConversionData(std::get<1>(components))
           || RequiresConversionData(std::get<2>(components))
           || RequiresConversionData(std::get<3>(components));
  }

  // MARK: CSS relative color parse type (components are Variants with CSS namespaced primitive, includes
  // symbol values)

  /// @brief e.g. for GetCSSColorParseTypeWithCalcAndSymbolsComponentTypeList<ColorRGBFunction<SRGB<float>>,
  /// 2>
  /// -> TypeList<css::Percentage<>, css::Number<>, keywords::None, css::Symbol>
  template <typename Descriptor, size_t Index>
  using GetCSSColorParseTypeWithCalcAndSymbolsComponentTypeList =
    PlusSymbol<typename GetComponent<Descriptor, Index>::ResultTypeList>;

  // e.g. for GetCSSColorParseTypeWithCalcAndSymbolsComponentResult<ColorRGBFunction<SRGB<float>>, 2> ->
  // Variant<css::Percentage<>, css::Number<>, keywords::None, css::Symbol>
  template <typename Descriptor, size_t Index>
  using GetCSSColorParseTypeWithCalcAndSymbolsComponentResult =
    ApplyTypeList<GetCSSColorParseTypeWithCalcAndSymbolsComponentTypeList<Descriptor, Index>,
                  VariantOrSingle>;

  // e.g. for CSSColorParseTypeWithCalcAndSymbols<ColorRGBFunction<T>> ->
  // std::tuple<Variant<css::Percentage<>, css::Number<>, keywords::None, css::Symbol>, ...>
  template <typename Descriptor>
  using CSSColorParseTypeWithCalcAndSymbols =
    std::tuple<GetCSSColorParseTypeWithCalcAndSymbolsComponentResult<Descriptor, 0>,
               GetCSSColorParseTypeWithCalcAndSymbolsComponentResult<Descriptor, 1>,
               GetCSSColorParseTypeWithCalcAndSymbolsComponentResult<Descriptor, 2>,
               Maybe<GetCSSColorParseTypeWithCalcAndSymbolsComponentResult<Descriptor, 3>>>;

  template <typename Descriptor>
  KRYS_NODISCARD bool ComponentsContainsUnevaluatedCalc(
    const CSSColorParseTypeWithCalcAndSymbols<Descriptor> &components) noexcept
  {
    return IsUnevaluatedCalc(std::get<0>(components)) || IsUnevaluatedCalc(std::get<1>(components))
           || IsUnevaluatedCalc(std::get<2>(components)) || IsUnevaluatedCalc(std::get<3>(components));
  }

  template <typename Descriptor>
  KRYS_NODISCARD bool ComponentsRequireConversionData(
    const CSSColorParseTypeWithCalcAndSymbols<Descriptor> &components) noexcept
  {
    return RequiresConversionData(std::get<0>(components)) || RequiresConversionData(std::get<1>(components))
           || RequiresConversionData(std::get<2>(components))
           || RequiresConversionData(std::get<3>(components));
  }

  // MARK: - Shared Component Descriptors

  constexpr auto AlphaComponent =
    ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None> {
      .Symbol = ValueId::Alpha, .Min = 0.0, .Max = 1.0};

  constexpr auto AlphaLegacyComponent =
    ColorComponent<css::specified::Percentage<>, css::specified::Number<>> {
      .Symbol = ValueId::Alpha, .Min = 0.0, .Max = 1.0};

  // MARK: - Color Function Descriptors

  // <modern-rgb-syntax>  =  rgb( [<number> | <percentage> | none]{3} [ / [<alpha-value> | none] ]? )
  // <modern-rgba-syntax> = rgba( [<number> | <percentage> | none]{3} [ / [<alpha-value> | none] ]? )
  struct RGBFunctionModernAbsolute
  {
    using ColorType = SRGBA<float>;
    using Canonical = RGBFunctionModernAbsolute;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = true;
    constexpr static bool AllowConversionTo8BitSRGB = true;
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"rgb";

    using R = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using G = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using B = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components = std::make_tuple(R {.Symbol = ValueId::R,
                                                          .Min = 0.0,
                                                          .Max = 255.0,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       G {.Symbol = ValueId::G,
                                                          .Min = 0.0,
                                                          .Max = 255.0,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       B {.Symbol = ValueId::B,
                                                          .Min = 0.0,
                                                          .Max = 255.0,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       AlphaComponent);
  };

  template <typename T>
  concept RGBFunctionLegacyComponent =
    SameType<T, css::specified::Percentage<>> || SameType<T, css::specified::Number<>>;

  // <legacy-rgb-syntax>  =  rgb( <percentage>#{3} , <alpha-value>? ) |  rgb( <number>#{3} , <alpha-value>? )
  // <legacy-rgba-syntax> = rgba( <percentage>#{3} , <alpha-value>? ) | rgba( <number>#{3} , <alpha-value>? )
  template <RGBFunctionLegacyComponent Component>
  struct RGBFunctionLegacy
  {
    using ColorType = SRGBA<float>;
    using Canonical = RGBFunctionModernAbsolute;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = true;
    constexpr static bool AllowConversionTo8BitSRGB = true;
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Legacy;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"rgb";

    using R = ColorComponent<Component>;
    using G = ColorComponent<Component>;
    using B = ColorComponent<Component>;

    constexpr static auto Components = std::make_tuple(R {.Symbol = ValueId::R,
                                                          .Min = 0.0,
                                                          .Max = 255.0,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       G {.Symbol = ValueId::G,
                                                          .Min = 0.0,
                                                          .Max = 255.0,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       B {.Symbol = ValueId::B,
                                                          .Min = 0.0,
                                                          .Max = 255.0,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       AlphaLegacyComponent);
  };

  // <modern-rgb-syntax>  =  rgb( [from <color>] [<number> | <percentage> | none]{3}
  //                             [ / [<alpha-value> | none] ]? )
  // <modern-rgba-syntax> = rgba( [from <color>] [<number> | <percentage> | none]{3}
  //                             [ / [<alpha-value> | none] ]? )
  struct RGBFunctionModernRelative
  {
    using ColorType = ExtendedSRGBA<float>;
    using Canonical = RGBFunctionModernRelative;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = true;
    constexpr static bool AllowConversionTo8BitSRGB = true;
    constexpr static ColourFlags FlagsForRelative = ColourFlag::UseColorFunctionSerialisation;
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"rgb";

    using R = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using G = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using B = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components = std::make_tuple(R {.Symbol = ValueId::R,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       G {.Symbol = ValueId::G,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       B {.Symbol = ValueId::B,
                                                          .NumberMultiplier = 1.0 / 255.0,
                                                          .PercentMultiplier = 255.0 / 100.0,
                                                          .SymbolMultiplier = 255.0},
                                                       AlphaComponent);
  };

  // <modern-hsl-syntax>  =  hsl( [from <color>]? [<hue> | none] [<percentage> | <number> | none]{2}
  //                             [ / [<alpha-value> | none] ]? )
  // <modern-hsla-syntax> = hsla( [from <color>]? [<hue> | none] [<percentage> | <number> | none]{2}
  //                             [ / [<alpha-value> | none] ]? )
  struct HSLFunctionModern
  {
    using ColorType = HSLA<float>;
    using Canonical = HSLFunctionModern;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = true;
    constexpr static bool AllowConversionTo8BitSRGB = true;
    constexpr static ColourFlags FlagsForRelative = ColourFlag::UseColorFunctionSerialisation;
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"hsl";

    using H = ColorComponent<css::specified::Angle<>, css::specified::Number<>, keywords::None>;
    using S = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using L = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components =
      std::make_tuple(H {.Symbol = ValueId::H, .Type = ColourComponentType::Angle},
                      S {.Symbol = ValueId::S, .Min = 0.0, .PercentMultiplier = 1.0},
                      L {.Symbol = ValueId::L, .PercentMultiplier = 1.0}, AlphaComponent);
  };

  // <legacy-hsl-syntax>  =  hsl( <hue>, <percentage>, <percentage>, <alpha-value>? )
  // <legacy-hsla-syntax> = hsla( <hue>, <percentage>, <percentage>, <alpha-value>? )
  struct HSLFunctionLegacy
  {
    using ColorType = HSLA<float>;
    using Canonical = HSLFunctionModern;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = true;
    constexpr static bool AllowConversionTo8BitSRGB = true;
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Legacy;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"hsl";

    using H = ColorComponent<css::specified::Angle<>, css::specified::Number<>>;
    using S = ColorComponent<css::specified::Percentage<>>;
    using L = ColorComponent<css::specified::Percentage<>>;

    constexpr static auto Components =
      std::make_tuple(H {.Symbol = ValueId::H, .Type = ColourComponentType::Angle},
                      S {.Symbol = ValueId::S, .Min = 0.0, .PercentMultiplier = 1.0},
                      L {.Symbol = ValueId::L, .PercentMultiplier = 1.0}, AlphaLegacyComponent);
  };

  // hwb() = hwb( [from <color>]? [<hue> | none] [<percentage> | <number> | none]{2} [ / [<alpha-value> |
  // none] ]? )
  struct HWBFunction
  {
    using ColorType = HWBA<float>;
    using Canonical = HWBFunction;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = true;
    constexpr static bool AllowConversionTo8BitSRGB = true;
    constexpr static ColourFlags FlagsForRelative = ColourFlag::UseColorFunctionSerialisation;
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"hwb";

    using H = ColorComponent<css::specified::Angle<>, css::specified::Number<>, keywords::None>;
    using W = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using B = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components =
      std::make_tuple(H {.Symbol = ValueId::H, .Type = ColourComponentType::Angle},
                      W {.Symbol = ValueId::W, .PercentMultiplier = 1.0},
                      B {.Symbol = ValueId::B, .PercentMultiplier = 1.0}, AlphaComponent);
  };

  // lab() = lab( [from <color>]? [<percentage> | <number> | none]{3} [ / [<alpha-value> | none] ]? )
  struct LabFunction
  {
    using ColorType = Lab<float>;
    using Canonical = LabFunction;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = false;
    constexpr static bool AllowConversionTo8BitSRGB = false;
    constexpr static ColourFlags FlagsForRelative = {};
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"lab";

    using L = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using A = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using B = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components =
      std::make_tuple(L {.Symbol = ValueId::L, .Min = 0.0, .Max = 100.0, .PercentMultiplier = 1.0},
                      A {.Symbol = ValueId::A, .PercentMultiplier = 125.0 / 100.0},
                      B {.Symbol = ValueId::B, .PercentMultiplier = 125.0 / 100.0}, AlphaComponent);
  };

  // lch() = lch( [from <color>]? [<percentage> | <number> | none]{2} [<hue> | none] [ / [<alpha-value> |
  // none] ]? )
  struct LCHFunction
  {
    using ColorType = LCHA<float>;
    using Canonical = LCHFunction;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = false;
    constexpr static bool AllowConversionTo8BitSRGB = false;
    constexpr static ColourFlags FlagsForRelative = {};
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"lch";

    using L = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using C = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using H = ColorComponent<css::specified::Angle<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components =
      std::make_tuple(L {.Symbol = ValueId::L, .Min = 0.0, .Max = 100.0, .PercentMultiplier = 1.0},
                      C {.Symbol = ValueId::C, .Min = 0.0, .PercentMultiplier = 150.0 / 100.0},
                      H {.Symbol = ValueId::H, .Type = ColourComponentType::Angle}, AlphaComponent);
  };

  // oklab() = oklab( [from <color>]? [<percentage> | <number> | none]{3} [ / [<alpha-value> | none] ]? )
  struct OKLabFunction
  {
    using ColorType = OKLab<float>;
    using Canonical = OKLabFunction;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = false;
    constexpr static bool AllowConversionTo8BitSRGB = false;
    constexpr static ColourFlags FlagsForRelative = {};
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"oklab";

    using L = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using A = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using B = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components =
      std::make_tuple(L {.Symbol = ValueId::L, .Min = 0.0, .Max = 1.0},
                      A {.Symbol = ValueId::A, .PercentMultiplier = 0.4 / 100.0},
                      B {.Symbol = ValueId::B, .PercentMultiplier = 0.4 / 100.0}, AlphaComponent);
  };

  // oklch() = oklch( [from <color>]? [<percentage> | <number> | none]{2} [<hue> | none] [ / [<alpha-value> |
  // none] ]? )
  struct OKLCHFunction
  {
    using ColorType = OKLCHA<float>;
    using Canonical = OKLCHFunction;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = false;
    constexpr static bool AllowConversionTo8BitSRGB = false;
    constexpr static ColourFlags FlagsForRelative = {};
    constexpr static ColourFlags FlagsForAbsolute = {};
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = false;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"oklch";

    using L = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using C = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using H = ColorComponent<css::specified::Angle<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components =
      std::make_tuple(L {.Symbol = ValueId::L, .Min = 0.0, .Max = 1.0},
                      C {.Symbol = ValueId::C, .Min = 0.0, .PercentMultiplier = 0.4 / 100.0},
                      H {.Symbol = ValueId::H, .Type = ColourComponentType::Angle}, AlphaComponent);
  };

  // color() = color( [from <color>]? <rgb-params> [ / [ <alpha-value> | none ] ]? )
  // <rgb-params> = <rgb-color-space> [ <number> | <percentage> | none ]{3}
  // <rgb-color-space> = srgb | srgb-linear | display-p3 | a98-rgb | prophoto-rgb | rec2020
  template <typename T>
  struct ColorRGBFunction
  {
    using ColorType = T;
    using Canonical = ColorRGBFunction<T>;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = false;
    constexpr static bool AllowConversionTo8BitSRGB = false;
    constexpr static ColourFlags FlagsForRelative = ColourFlag::UseColorFunctionSerialisation;
    constexpr static ColourFlags FlagsForAbsolute = ColourFlag::UseColorFunctionSerialisation;
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = true;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"color";

    using R = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using G = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using B = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components = std::make_tuple(R {.Symbol = ValueId::R}, G {.Symbol = ValueId::G},
                                                       B {.Symbol = ValueId::B}, AlphaComponent);
  };

  // color() = color( [from <color>]? <xyz-params> [ / [ <alpha-value> | none ] ]? )
  // <xyz-params> = <xyz-color-space> [ <number> | <percentage> | none ]{3}
  // <xyz-color-space> = xyz | xyz-d50 | xyz-d65
  template <typename T>
  struct ColorXYZFunction
  {
    using ColorType = T;
    using Canonical = ColorXYZFunction<T>;
    constexpr static bool AllowEagerEvaluationOfResolvableCalc = false;
    constexpr static bool AllowConversionTo8BitSRGB = false;
    constexpr static ColourFlags FlagsForRelative = ColourFlag::UseColorFunctionSerialisation;
    constexpr static ColourFlags FlagsForAbsolute = ColourFlag::UseColorFunctionSerialisation;
    constexpr static auto Syntax = ColorFunctionSyntax::Modern;
    constexpr static bool UsesColorFunctionForSerialisation = true;
    constexpr static CSSOMStringView SerialisationFunctionName = u8"color";

    using X = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using Y = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;
    using Z = ColorComponent<css::specified::Percentage<>, css::specified::Number<>, keywords::None>;

    constexpr static auto Components = std::make_tuple(X {.Symbol = ValueId::X}, Y {.Symbol = ValueId::Y},
                                                       Z {.Symbol = ValueId::Z}, AlphaComponent);
  };
}
