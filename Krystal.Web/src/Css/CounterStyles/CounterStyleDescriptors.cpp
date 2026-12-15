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

#include "Krystal.Web/Css/CounterStyles/CounterStyleDescriptors.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/AdditiveSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleFallback.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleNegative.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStylePad.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleRangeDescriptor.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSpeakAs.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSystemDescriptor.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/Types/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Properties/Descriptors.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"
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
      return ToComputed(integer, ToLengthConversionData::WithoutElement()).Value;
    }

    KRYS_NODISCARD CSSOMString NameText(const CounterStyleName &name) noexcept
    {
      return name == null ? CSSOMString() : name.ToString();
    }
  }

  CounterStyleSystem ToCounterStyleSystem(const specified::CounterStyleSystemDescriptor &system) noexcept
  {
    auto systemKeyword = krys::SwitchOn(
      system, [](const specified::FixedCounterStyleSystem &) { return KeywordId::Fixed; },
      [](const specified::ExtendsCounterStyleSystem &) { return KeywordId::Extends; },
      [](auto keyword) { return keyword.Value; });
    switch (systemKeyword)
    {
      case KeywordId::Cyclic:
      {
        return CounterStyleSystem::Cyclic;
      }
      case KeywordId::Fixed:
      {
        return CounterStyleSystem::Fixed;
      }
      case KeywordId::Symbolic:
      {
        return CounterStyleSystem::Symbolic;
      }
      case KeywordId::Alphabetic:
      {
        return CounterStyleSystem::Alphabetic;
      }
      case KeywordId::Numeric:
      {
        return CounterStyleSystem::Numeric;
      }
      case KeywordId::Additive:
      {
        return CounterStyleSystem::Additive;
      }
      case KeywordId::InternalDisclosureClosed:
      {
        return CounterStyleSystem::DisclosureClosed;
      }
      case KeywordId::InternalDisclosureOpen:
      {
        return CounterStyleSystem::DisclosureOpen;
      }
      case KeywordId::InternalSimplifiedChineseInformal:
      {
        return CounterStyleSystem::SimplifiedChineseInformal;
      }
      case KeywordId::InternalSimplifiedChineseFormal:
      {
        return CounterStyleSystem::SimplifiedChineseFormal;
      }
      case KeywordId::InternalTraditionalChineseInformal:
      {
        return CounterStyleSystem::TraditionalChineseInformal;
      }
      case KeywordId::InternalTraditionalChineseFormal:
      {
        return CounterStyleSystem::TraditionalChineseFormal;
      }
      case KeywordId::InternalEthiopicNumeric:
      {
        return CounterStyleSystem::EthiopicNumeric;
      }
      case KeywordId::Extends:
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

  CounterStyleRanges ToCounterStyleRanges(const specified::CounterStyleRangeDescriptor &range) noexcept
  {
    const auto *ranges = std::get_if<CommaSeparated<SmallList<specified::CounterStyleRange, 0>>>(&range);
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
    for (const auto &bounds : *ranges)
    {
      result.emplace_back(boundOf(bounds.Lower(), std::numeric_limits<int32>::min()),
                          boundOf(bounds.Upper(), std::numeric_limits<int32>::max()));
    }
    return result;
  }

  // FIXME: Support <image> symbols, which are empty.
  CounterStyleSymbol ToCounterStyleSymbol(const specified::CounterStyleSymbol &symbol) noexcept
  {
    return krys::SwitchOn(
      symbol, [](const CSSOMStringAtom &string) { return CounterStyleSymbol {false, string.ToString()}; },
      [](const Indirect<specified::Image> &) { return CounterStyleSymbol {}; },
      [](const CustomIdentifier &identifier)
      { return CounterStyleSymbol {true, identifier.Value.ToString()}; });
  }

  CounterStyleAdditiveSymbols
    ToCounterStyleAdditiveSymbols(const specified::AdditiveSymbols &symbols) noexcept
  {
    CounterStyleAdditiveSymbols result;
    for (const auto &additiveSymbol : symbols.Value)
    {
      auto weight = static_cast<uint32>(CounterStyleDescriptorInteger(additiveSymbol.Weight()));
      result.emplace_back(ToCounterStyleSymbol(additiveSymbol.Symbol()), weight);
    }
    return result;
  }

  CounterStylePad ToCounterStylePad(const specified::CounterStylePad &pad) noexcept
  {
    return {static_cast<uint32>(CounterStyleDescriptorInteger(pad.MinimumLength())),
            ToCounterStyleSymbol(pad.Symbol())};
  }

  CounterStyleNegativeSymbols
    ToCounterStyleNegativeSymbols(const specified::CounterStyleNegative &negative) noexcept
  {
    CounterStyleNegativeSymbols result;
    result.Prefix = ToCounterStyleSymbol(negative.Prefix());
    if (negative.Suffix())
    {
      result.Suffix = ToCounterStyleSymbol(*negative.Suffix());
      result.HasSuffix = true;
    }
    return result;
  }

  List<CounterStyleSymbol> ToCounterStyleSymbols(const specified::CounterStyleSymbols &symbols) noexcept
  {
    List<CounterStyleSymbol> result;
    for (const auto &symbol : symbols)
    {
      // FIXME: Support <image> symbols, which are skipped.
      if (!std::holds_alternative<Indirect<specified::Image>>(symbol))
      {
        result.push_back(ToCounterStyleSymbol(symbol));
      }
    }
    return result;
  }

  CounterStyleSystemData
    ToCounterStyleSystemData(const specified::CounterStyleSystemDescriptor &system) noexcept
  {
    CounterStyleSystemData result {CounterStyleName(u8"decimal"sv), 1};
    if (const auto *extends = std::get_if<specified::ExtendsCounterStyleSystem>(&system))
    {
      result.first = CounterStyleName(extends->Name().Value);
    }
    else if (const auto *fixed = std::get_if<specified::FixedCounterStyleSystem>(&system);
             fixed && fixed->FirstSymbolValue())
    {
      result.second = static_cast<int32>(CounterStyleDescriptorInteger(*fixed->FirstSymbolValue()));
    }
    return result;
  }

  CounterStyleDescriptors
    CounterStyleDescriptors::Create(CounterStyleName name,
                                    const specified::CounterStyleDescriptors &specified) noexcept
  {
    CounterStyleDescriptors descriptors {
      .Name = krys::move(name),
      .System = CounterStyleSystem::Symbolic,
      // @see https://www.w3.org/TR/css-counter-styles-3/#counter-style-suffix
      // ("." full stop followed by a space)
      .Suffix = {false, u8". "},
      .FallbackName = CounterStyleName(u8"decimal"sv),
      .SpeakAs = CounterStyleSpeakAs::Auto,
      .ExtendsName = CounterStyleName(u8"decimal"sv),
      // @see https://www.w3.org/TR/css-counter-styles-3/#first-symbol-value
      .FixedSystemFirstSymbolValue = 1,
    };
    if (specified.System)
    {
      descriptors.System = ToCounterStyleSystem(*specified.System);
      descriptors.SetSystemData(ToCounterStyleSystemData(*specified.System));
    }
    if (specified.Negative)
    {
      descriptors.NegativeSymbols = ToCounterStyleNegativeSymbols(*specified.Negative);
    }
    if (specified.Prefix)
    {
      descriptors.Prefix = ToCounterStyleSymbol(*specified.Prefix);
    }
    if (specified.Suffix)
    {
      descriptors.Suffix = ToCounterStyleSymbol(*specified.Suffix);
    }
    if (specified.Range)
    {
      descriptors.Ranges = ToCounterStyleRanges(*specified.Range);
    }
    if (specified.Pad)
    {
      descriptors.Pad = ToCounterStylePad(*specified.Pad);
    }
    if (specified.Fallback)
    {
      descriptors.FallbackName = CounterStyleName(specified.Fallback->Value);
    }
    if (specified.Symbols)
    {
      descriptors.Symbols = ToCounterStyleSymbols(*specified.Symbols);
    }
    if (specified.AdditiveSymbols)
    {
      descriptors.AdditiveSymbols = ToCounterStyleAdditiveSymbols(*specified.AdditiveSymbols);
    }
    for (auto id : specified.Order)
    {
      descriptors.ExplicitlySetDescriptors |= id;
    }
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
    ExplicitlySetDescriptors |= DescriptorId::CounterStyleNegative;
  }

  void CounterStyleDescriptors::SetPrefix(CounterStyleSymbol prefix) noexcept
  {
    if (Prefix == prefix)
    {
      return;
    }
    Prefix = krys::move(prefix);
    ExplicitlySetDescriptors |= DescriptorId::CounterStylePrefix;
  }

  void CounterStyleDescriptors::SetSuffix(CounterStyleSymbol suffix) noexcept
  {
    if (Suffix == suffix)
    {
      return;
    }
    Suffix = krys::move(suffix);
    ExplicitlySetDescriptors |= DescriptorId::CounterStyleSuffix;
  }

  void CounterStyleDescriptors::SetRanges(CounterStyleRanges ranges) noexcept
  {
    if (Ranges == ranges)
    {
      return;
    }
    Ranges = krys::move(ranges);
    ExplicitlySetDescriptors |= DescriptorId::CounterStyleRange;
  }

  void CounterStyleDescriptors::SetPad(CounterStylePad pad) noexcept
  {
    if (Pad == pad)
    {
      return;
    }
    Pad = krys::move(pad);
    ExplicitlySetDescriptors |= DescriptorId::CounterStylePad;
  }

  void CounterStyleDescriptors::SetFallbackName(CounterStyleName name) noexcept
  {
    if (FallbackName == name)
    {
      return;
    }
    FallbackName = krys::move(name);
    ExplicitlySetDescriptors |= DescriptorId::CounterStyleFallback;
  }

  void CounterStyleDescriptors::SetSymbols(List<CounterStyleSymbol> symbols) noexcept
  {
    if (Symbols == symbols || !AreSymbolsValidForSystem(System, symbols, AdditiveSymbols))
    {
      return;
    }
    Symbols = krys::move(symbols);
    ExplicitlySetDescriptors |= DescriptorId::CounterStyleSymbols;
  }

  void CounterStyleDescriptors::SetAdditiveSymbols(CounterStyleAdditiveSymbols additiveSymbols) noexcept
  {
    if (AdditiveSymbols == additiveSymbols || !AreSymbolsValidForSystem(System, Symbols, additiveSymbols))
    {
      return;
    }
    AdditiveSymbols = krys::move(additiveSymbols);
    ExplicitlySetDescriptors |= DescriptorId::CounterStyleAdditiveSymbols;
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
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStyleSystem))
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
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStyleNegative))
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
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStylePrefix))
    {
      return {};
    }
    return Prefix.CssText();
  }

  CSSOMString CounterStyleDescriptors::SuffixCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStyleSuffix))
    {
      return {};
    }
    return Suffix.CssText();
  }

  CSSOMString CounterStyleDescriptors::RangesCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStyleRange))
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
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStylePad))
    {
      return {};
    }
    return Pad.CssText();
  }

  CSSOMString CounterStyleDescriptors::FallbackCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStyleFallback))
    {
      return {};
    }
    return NameText(FallbackName);
  }

  CSSOMString CounterStyleDescriptors::SymbolsCSSText() const noexcept
  {
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStyleSymbols))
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
    if (!ExplicitlySetDescriptors.contains(DescriptorId::CounterStyleAdditiveSymbols))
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
