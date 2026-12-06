/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/CounterStyles/CounterStyleDescriptors.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/Specified/CounterStyleDescriptors.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include <algorithm>
#include <limits>
#include <string>

namespace krys::web::css
{
  using namespace std::string_view_literals;

  namespace
  {
    /// @brief The value of a counter-style descriptor's integer, calc() resolved without an element.
    template <auto R>
    KRYS_NODISCARD int64 CounterStyleDescriptorInteger(const specified::Integer<R> &integer) noexcept
    {
      return style::ConvertToStyle(integer, ToLengthConversionData::WithoutElement()).Value;
    }

    KRYS_NODISCARD CSSOMString NameText(const CounterStyleName &name) noexcept
    {
      return name == null ? CSSOMString() : name.ToString();
    }

    KRYS_NODISCARD CounterStyleRanges RangeFromStyleProperties(const StyleProperties &properties) noexcept
    {
      auto ranges = properties.GetPropertyCSSValue(PropertyId::Range);
      if (!ranges)
      {
        return {};
      }
      return RangeFromValue(krys::move(ranges));
    }

    KRYS_NODISCARD CounterStyleSymbol SymbolFromValue(const Value *value) noexcept
    {
      auto *primitiveValue = DynamicDowncast<PrimitiveValue>(value);
      if (!primitiveValue)
      {
        return {};
      }

      return {primitiveValue->IsCustomIdent(), primitiveValue->StringValue()};
    }

    KRYS_NODISCARD CounterStyleName NameFromValue(const Ref<Value> &value) noexcept
    {
      auto *primitiveValue = DynamicDowncast<PrimitiveValue>(*value);
      if (!primitiveValue)
      {
        return null;
      }

      return CounterStyleName(primitiveValue->StringValue());
    }

    KRYS_NODISCARD CounterStyleAdditiveSymbols
      AdditiveSymbolsFromStyleProperties(const StyleProperties &properties) noexcept
    {
      auto value = properties.GetPropertyCSSValue(PropertyId::AdditiveSymbols);
      if (!value)
      {
        return {};
      }
      return AdditiveSymbolsFromValue(krys::move(value));
    }

    KRYS_NODISCARD CounterStylePad PadFromStyleProperties(const StyleProperties &properties) noexcept
    {
      auto value = properties.GetPropertyCSSValue(PropertyId::Pad);
      if (!value)
      {
        return {};
      }
      return PadFromValue(krys::move(value));
    }

    KRYS_NODISCARD CounterStyleNegativeSymbols
      NegativeSymbolsFromStyleProperties(const StyleProperties &properties) noexcept
    {
      auto negative = properties.GetPropertyCSSValue(PropertyId::Negative);
      if (!negative)
      {
        return {};
      }
      return NegativeSymbolsFromValue(krys::move(negative));
    }

    KRYS_NODISCARD List<CounterStyleSymbol>
      SymbolsFromStyleProperties(const StyleProperties &properties) noexcept
    {
      auto symbolsValues = properties.GetPropertyCSSValue(PropertyId::Symbols);
      if (!symbolsValues)
      {
        return {};
      }
      return SymbolsFromValue(krys::move(symbolsValues));
    }

    KRYS_NODISCARD CounterStyleName
      FallbackNameFromStyleProperties(const StyleProperties &properties) noexcept
    {
      auto fallback = properties.GetPropertyCSSValue(PropertyId::Fallback);
      if (!fallback)
      {
        return CounterStyleName(u8"decimal"sv);
      }
      return FallbackNameFromValue(fallback);
    }

    KRYS_NODISCARD CounterStyleSymbol PrefixFromStyleProperties(const StyleProperties &properties) noexcept
    {
      auto prefix = properties.GetPropertyCSSValue(PropertyId::Prefix);
      if (!prefix)
      {
        return {};
      }
      return SymbolFromValue(prefix.get());
    }

    KRYS_NODISCARD CounterStyleSymbol SuffixFromStyleProperties(const StyleProperties &properties) noexcept
    {
      auto suffix = properties.GetPropertyCSSValue(PropertyId::Suffix);
      // https://www.w3.org/TR/css-counter-styles-3/#counter-style-suffix
      // ("." full stop followed by a space)
      if (!suffix)
      {
        return {false, u8". "};
      }
      return SymbolFromValue(suffix.get());
    }

    KRYS_NODISCARD CounterStyleSystemData ExtractSystemDataFromStyleProperties(
      const StyleProperties &properties, CounterStyleSystem system) noexcept
    {
      auto systemValue = properties.GetPropertyCSSValue(PropertyId::System);
      // If no value is provided after `fixed`, the first synbol value is implicitly 1
      // (https://www.w3.org/TR/css-counter-styles-3/#first-symbol-value).
      if (!systemValue)
      {
        return {CounterStyleName(u8"decimal"sv), 1};
      }

      return ExtractSystemDataFromValue(krys::move(systemValue), system);
    }
  }

  CounterStyleSystem ToCounterStyleSystemEnum(const Value *system) noexcept
  {
    if (!system)
    {
      return CounterStyleSystem::Symbolic;
    }

    auto systemKeyword = krys::SwitchOn(
      Downcast<TypedValue<specified::CounterStyleSystemDescriptor>>(*system).Get().Value,
      [](const specified::FixedCounterStyleSystem &) { return ValueId::Fixed; },
      [](const specified::ExtendsCounterStyleSystem &) { return ValueId::Extends; },
      [](auto keyword) { return keyword.Value; });
    switch (systemKeyword)
    {
      case ValueId::Cyclic:
      {
        return CounterStyleSystem::Cyclic;
      }
      case ValueId::Fixed:
      {
        return CounterStyleSystem::Fixed;
      }
      case ValueId::Symbolic:
      {
        return CounterStyleSystem::Symbolic;
      }
      case ValueId::Alphabetic:
      {
        return CounterStyleSystem::Alphabetic;
      }
      case ValueId::Numeric:
      {
        return CounterStyleSystem::Numeric;
      }
      case ValueId::Additive:
      {
        return CounterStyleSystem::Additive;
      }
      case ValueId::InternalDisclosureClosed:
      {
        return CounterStyleSystem::DisclosureClosed;
      }
      case ValueId::InternalDisclosureOpen:
      {
        return CounterStyleSystem::DisclosureOpen;
      }
      case ValueId::InternalSimplifiedChineseInformal:
      {
        return CounterStyleSystem::SimplifiedChineseInformal;
      }
      case ValueId::InternalSimplifiedChineseFormal:
      {
        return CounterStyleSystem::SimplifiedChineseFormal;
      }
      case ValueId::InternalTraditionalChineseInformal:
      {
        return CounterStyleSystem::TraditionalChineseInformal;
      }
      case ValueId::InternalTraditionalChineseFormal:
      {
        return CounterStyleSystem::TraditionalChineseFormal;
      }
      case ValueId::InternalEthiopicNumeric:
      {
        return CounterStyleSystem::EthiopicNumeric;
      }
      case ValueId::Extends:
      {
        return CounterStyleSystem::Extends;
      }
      default:
      {
        krys_debug_assert_msg(false, "Not a counter style system.");
        return CounterStyleSystem::Symbolic;
      }
    }
  }

  CounterStyleRanges RangeFromValue(const Ref<Value> &value) noexcept
  {
    const auto *ranges = std::get_if<CommaSeparatedList<specified::CounterStyleRange>>(
      &Downcast<TypedValue<specified::CounterStyleRangeDescriptor>>(*value).Get().Value);
    if (!ranges)
    {
      return {};
    }
    auto boundOf = [](const specified::CounterStyleRangeBound &bound, int32 infinite) -> int32
    {
      const auto *integer = std::get_if<specified::Integer<>>(&bound);
      return integer ? static_cast<int32>(CounterStyleDescriptorInteger(*integer)) : infinite;
    };
    CounterStyleRanges result;
    for (const auto &range : *ranges)
    {
      result.emplace_back(boundOf(range.Lower, std::numeric_limits<int32>::min()),
                          boundOf(range.Upper, std::numeric_limits<int32>::max()));
    }
    return result;
  }

  CounterStyleSymbol SymbolFromValue(const RefPtr<Value> &value) noexcept
  {
    return SymbolFromValue(value.get());
  }

  CounterStyleAdditiveSymbols AdditiveSymbolsFromValue(const Ref<Value> &value) noexcept
  {
    CounterStyleAdditiveSymbols result;
    for (const auto &additiveSymbol : Downcast<TypedValue<specified::AdditiveSymbols>>(*value).Get().Value)
    {
      auto weight = static_cast<uint32>(CounterStyleDescriptorInteger(additiveSymbol.Weight));
      result.emplace_back(SymbolFromValue(additiveSymbol.Symbol.get()), weight);
    }
    return result;
  }

  CounterStylePad PadFromValue(const Ref<Value> &value) noexcept
  {
    auto &list = Downcast<ValueList>(*value);
    krys_debug_assert(list.size() == 2);
    auto length = Downcast<PrimitiveValue>(list[0]).ResolveAsInteger<int32>(
      css::ToLengthConversionData::WithoutElement());
    krys_debug_assert(length >= 0);
    return {static_cast<uint32>(std::max(0, length)), SymbolFromValue(&list[1])};
  }

  CounterStyleNegativeSymbols NegativeSymbolsFromValue(const Ref<Value> &value) noexcept
  {
    CounterStyleNegativeSymbols result;
    if (auto *list = DynamicDowncast<ValueList>(*value))
    {
      krys_debug_assert(list->size() == 2);
      result.Prefix = SymbolFromValue(&(*list)[0]);
      result.Suffix = SymbolFromValue(&(*list)[1]);
      result.HasSuffix = true;
    }
    else
    {
      result.Prefix = SymbolFromValue(value.get());
    }
    return result;
  }

  List<CounterStyleSymbol> SymbolsFromValue(const Ref<Value> &value) noexcept
  {
    List<CounterStyleSymbol> result;
    for (const auto &symbolValue : Downcast<ValueList>(*value))
    {
      // Only primitive values give a (non-null) symbol.
      if (Is<PrimitiveValue>(symbolValue))
      {
        result.push_back(SymbolFromValue(&symbolValue));
      }
    }
    return result;
  }

  CounterStyleName FallbackNameFromValue(const Ref<Value> &value) noexcept
  {
    return NameFromValue(value);
  }

  CounterStyleSystemData ExtractSystemDataFromValue(const RefPtr<Value> &systemValue,
                                                    CounterStyleSystem system) noexcept
  {
    CounterStyleSystemData result {CounterStyleName(u8"decimal"sv), 1};
    if (!systemValue)
    {
      return result;
    }
    // `fixed` and `extends` can or must have an additional component.
    const auto &descriptor =
      Downcast<TypedValue<specified::CounterStyleSystemDescriptor>>(*systemValue).Get();
    if (const auto *extends = std::get_if<specified::ExtendsCounterStyleSystem>(&descriptor.Value);
        extends && system == CounterStyleSystem::Extends)
    {
      result.first = CounterStyleName(extends->Name.Value);
    }
    else if (const auto *fixed = std::get_if<specified::FixedCounterStyleSystem>(&descriptor.Value);
             fixed && fixed->FirstSymbolValue && system == CounterStyleSystem::Fixed)
    {
      result.second = static_cast<int32>(CounterStyleDescriptorInteger(*fixed->FirstSymbolValue));
    }
    return result;
  }

  void CounterStyleDescriptors::SetExplicitlySetDescriptors(const StyleProperties &properties) noexcept
  {
    auto set = [&](PropertyId id, CounterStyleDescriptor descriptor)
    {
      if (properties.GetPropertyCSSValue(id))
      {
        ExplicitlySetDescriptors |= descriptor;
      }
    };

    set(PropertyId::System, CounterStyleDescriptor::System);
    set(PropertyId::Negative, CounterStyleDescriptor::Negative);
    set(PropertyId::Prefix, CounterStyleDescriptor::Prefix);
    set(PropertyId::Suffix, CounterStyleDescriptor::Suffix);
    set(PropertyId::Range, CounterStyleDescriptor::Range);
    set(PropertyId::Pad, CounterStyleDescriptor::Pad);
    set(PropertyId::Fallback, CounterStyleDescriptor::Fallback);
    set(PropertyId::AdditiveSymbols, CounterStyleDescriptor::AdditiveSymbols);
    set(PropertyId::Symbols, CounterStyleDescriptor::Symbols);
    set(PropertyId::SpeakAs, CounterStyleDescriptor::SpeakAs);
  }

  CounterStyleDescriptors CounterStyleDescriptors::Create(CounterStyleName name,
                                                          const StyleProperties &properties) noexcept
  {
    auto systemValue = properties.GetPropertyCSSValue(PropertyId::System);
    auto system = ToCounterStyleSystemEnum(systemValue.get());
    auto systemData = ExtractSystemDataFromStyleProperties(properties, system);
    CounterStyleDescriptors descriptors {
      .Name = krys::move(name),
      .System = system,
      .NegativeSymbols = NegativeSymbolsFromStyleProperties(properties),
      .Prefix = PrefixFromStyleProperties(properties),
      .Suffix = SuffixFromStyleProperties(properties),
      .Ranges = RangeFromStyleProperties(properties),
      .Pad = PadFromStyleProperties(properties),
      .FallbackName = FallbackNameFromStyleProperties(properties),
      .Symbols = SymbolsFromStyleProperties(properties),
      .AdditiveSymbols = AdditiveSymbolsFromStyleProperties(properties),
      .SpeakAs = CounterStyleSpeakAs::Auto,
      .ExtendsName = systemData.first,
      .FixedSystemFirstSymbolValue = systemData.second,
      .ExplicitlySetDescriptors = {},
    };
    descriptors.SetExplicitlySetDescriptors(properties);
    return descriptors;
  }

  bool CounterStyleDescriptors::AreSymbolsValidForSystem(
    CounterStyleSystem system, const List<CounterStyleSymbol> &symbols,
    const CounterStyleAdditiveSymbols &additiveSymbols) noexcept
  {
    switch (system)
    {
      case CounterStyleSystem::Cyclic:
      case CounterStyleSystem::Fixed:
      case CounterStyleSystem::Symbolic:
      {
        return !symbols.empty();
      }
      case CounterStyleSystem::Alphabetic:
      case CounterStyleSystem::Numeric:
      {
        return symbols.size() >= 2u;
      }
      case CounterStyleSystem::Additive:
      {
        return !additiveSymbols.empty();
      }
      case CounterStyleSystem::SimplifiedChineseInformal:
      case CounterStyleSystem::SimplifiedChineseFormal:
      case CounterStyleSystem::TraditionalChineseInformal:
      case CounterStyleSystem::TraditionalChineseFormal:
      case CounterStyleSystem::EthiopicNumeric:
      case CounterStyleSystem::Extends:
      {
        return symbols.empty() && additiveSymbols.empty();
      }
      case CounterStyleSystem::DisclosureClosed:
      case CounterStyleSystem::DisclosureOpen:
      {
        return true;
      }
    }
    krys_unreachable();
  }

  bool CounterStyleDescriptors::IsValid() const noexcept
  {
    return AreSymbolsValidForSystem(System, Symbols, AdditiveSymbols);
  }

  void CounterStyleDescriptors::SetName(CounterStyleName name) noexcept
  {
    if (name == null || Name == name)
    {
      return;
    }
    Name = krys::move(name);
  }

  void CounterStyleDescriptors::SetSystemData(const CounterStyleSystemData &systemData) noexcept
  {
    if (ExtendsName == systemData.first && FixedSystemFirstSymbolValue == systemData.second)
    {
      return;
    }
    ExtendsName = systemData.first;
    FixedSystemFirstSymbolValue = systemData.second;
  }

  void CounterStyleDescriptors::SetNegative(CounterStyleNegativeSymbols negative) noexcept
  {
    if (NegativeSymbols == negative)
    {
      return;
    }
    NegativeSymbols = krys::move(negative);
    ExplicitlySetDescriptors |= CounterStyleDescriptor::Negative;
  }

  void CounterStyleDescriptors::SetPrefix(CounterStyleSymbol prefix) noexcept
  {
    if (Prefix == prefix)
    {
      return;
    }
    Prefix = krys::move(prefix);
    ExplicitlySetDescriptors |= CounterStyleDescriptor::Prefix;
  }

  void CounterStyleDescriptors::SetSuffix(CounterStyleSymbol suffix) noexcept
  {
    if (Suffix == suffix)
    {
      return;
    }
    Suffix = krys::move(suffix);
    ExplicitlySetDescriptors |= CounterStyleDescriptor::Suffix;
  }

  void CounterStyleDescriptors::SetRanges(CounterStyleRanges ranges) noexcept
  {
    if (Ranges == ranges)
    {
      return;
    }
    Ranges = krys::move(ranges);
    ExplicitlySetDescriptors |= CounterStyleDescriptor::Range;
  }

  void CounterStyleDescriptors::SetPad(CounterStylePad pad) noexcept
  {
    if (Pad == pad)
    {
      return;
    }
    Pad = krys::move(pad);
    ExplicitlySetDescriptors |= CounterStyleDescriptor::Pad;
  }

  void CounterStyleDescriptors::SetFallbackName(CounterStyleName name) noexcept
  {
    if (FallbackName == name)
    {
      return;
    }
    FallbackName = krys::move(name);
    ExplicitlySetDescriptors |= CounterStyleDescriptor::Fallback;
  }

  void CounterStyleDescriptors::SetSymbols(List<CounterStyleSymbol> symbols) noexcept
  {
    if (Symbols == symbols || !AreSymbolsValidForSystem(System, symbols, AdditiveSymbols))
    {
      return;
    }
    Symbols = krys::move(symbols);
    ExplicitlySetDescriptors |= CounterStyleDescriptor::Symbols;
  }

  void CounterStyleDescriptors::SetAdditiveSymbols(CounterStyleAdditiveSymbols additiveSymbols) noexcept
  {
    if (AdditiveSymbols == additiveSymbols || !AreSymbolsValidForSystem(System, Symbols, additiveSymbols))
    {
      return;
    }
    AdditiveSymbols = krys::move(additiveSymbols);
    ExplicitlySetDescriptors |= CounterStyleDescriptor::AdditiveSymbols;
  }

  CSSOMString CounterStyleSymbol::CssText() const noexcept
  {
    StringBuilder builder;
    if (IsCustomIdent)
    {
      SerialiseIdentifier(Text, builder);
    }
    else
    {
      SerialiseString(Text, builder);
    }
    return krys::move(builder).ToString();
  }

  CSSOMString CounterStyleDescriptors::NameCSSText() const noexcept
  {
    return NameText(Name);
  }

  CSSOMString CounterStyleDescriptors::SystemCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::System))
    {
      return {};
    }
    if (IsExtendedResolved)
    {
      return CSSOMString(u8"extends ") + NameText(ExtendsName);
    }

    switch (System)
    {
      case CounterStyleSystem::Cyclic:
      {
        return u8"cyclic";
      }
      case CounterStyleSystem::Numeric:
      {
        return u8"numeric";
      }
      case CounterStyleSystem::Alphabetic:
      {
        return u8"alphabetic";
      }
      case CounterStyleSystem::Symbolic:
      {
        return u8"symbolic";
      }
      case CounterStyleSystem::Additive:
      {
        return u8"additive";
      }
      case CounterStyleSystem::Fixed:
      {
        StringBuilder result;
        result.Append(u8"fixed ");
        result.Append(FixedSystemFirstSymbolValue);
        return krys::move(result).ToString();
      }
      case CounterStyleSystem::Extends:
      {
        return CSSOMString(u8"extends ") + NameText(ExtendsName);
      }
      // Internal values should not be exposed.
      case CounterStyleSystem::SimplifiedChineseInformal:
      case CounterStyleSystem::SimplifiedChineseFormal:
      case CounterStyleSystem::TraditionalChineseInformal:
      case CounterStyleSystem::TraditionalChineseFormal:
      case CounterStyleSystem::EthiopicNumeric:
      case CounterStyleSystem::DisclosureClosed:
      case CounterStyleSystem::DisclosureOpen:
      {
        return {};
      }
    }
    return {};
  }

  CSSOMString CounterStyleDescriptors::NegativeCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::Negative))
    {
      return {};
    }
    if (!NegativeSymbols.HasSuffix)
    {
      return NegativeSymbols.Prefix.CssText();
    }
    return NegativeSymbols.Prefix.CssText() + u8" " + NegativeSymbols.Suffix.CssText();
  }

  CSSOMString CounterStyleDescriptors::PrefixCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::Prefix))
    {
      return {};
    }
    return Prefix.CssText();
  }

  CSSOMString CounterStyleDescriptors::SuffixCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::Suffix))
    {
      return {};
    }
    return Suffix.CssText();
  }

  CSSOMString CounterStyleDescriptors::RangesCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::Range))
    {
      return {};
    }
    if (Ranges.empty())
    {
      return u8"auto";
    }

    StringBuilder builder;
    for (size_t i = 0uz; i < Ranges.size(); ++i)
    {
      if (i)
      {
        builder.Append(u8", "sv);
      }
      const auto &range = Ranges[i];
      if (range.first == std::numeric_limits<int32>::min())
      {
        builder.Append(u8"infinite"sv);
      }
      else
      {
        builder.Append(range.first);
      }
      builder.Append(u8' ');
      if (range.second == std::numeric_limits<int32>::max())
      {
        builder.Append(u8"infinite"sv);
      }
      else
      {
        builder.Append(range.second);
      }
    }
    return krys::move(builder).ToString();
  }

  CSSOMString CounterStylePad::CssText() const noexcept
  {
    StringBuilder result;
    result.Append(PadMinimumLength);
    result.Append(u8' ');
    result.Append(PadSymbol.CssText());
    return krys::move(result).ToString();
  }

  CSSOMString CounterStyleDescriptors::PadCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::Pad))
    {
      return {};
    }
    return Pad.CssText();
  }

  CSSOMString CounterStyleDescriptors::FallbackCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::Fallback))
    {
      return {};
    }
    return NameText(FallbackName);
  }

  CSSOMString CounterStyleDescriptors::SymbolsCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::Symbols))
    {
      return {};
    }
    StringBuilder builder;
    for (size_t i = 0uz; i < Symbols.size(); ++i)
    {
      if (i)
      {
        builder.Append(u8' ');
      }
      builder.Append(Symbols[i].CssText());
    }
    return krys::move(builder).ToString();
  }

  CSSOMString CounterStyleDescriptors::AdditiveSymbolsCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(CounterStyleDescriptor::AdditiveSymbols))
    {
      return {};
    }
    StringBuilder builder;
    for (size_t i = 0uz; i < AdditiveSymbols.size(); ++i)
    {
      if (i)
      {
        builder.Append(u8", "sv);
      }
      builder.Append(AdditiveSymbols[i].second);
      builder.Append(u8' ');
      builder.Append(AdditiveSymbols[i].first.CssText());
    }
    return krys::move(builder).ToString();
  }
}
