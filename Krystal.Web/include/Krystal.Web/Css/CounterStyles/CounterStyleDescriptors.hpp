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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/AdditiveSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleNegative.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStylePad.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleRangeDescriptor.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSpeakAs.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSystemDescriptor.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/Types/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Properties/DescriptorId.hpp"

namespace krys::web::css::specified
{
  struct CounterStyleDescriptors;
}

namespace krys::web::css
{
  using CounterStyleName = CSSOMStringAtom;
  using CounterStyleRanges = List<Pair<int32, int32>>;
  using CounterStyleSystemData = Pair<CounterStyleName, int32>;

  /// @brief A counter symbol: a string or an identifier.
  struct CounterStyleSymbol
  {
    bool IsCustomIdent {false};
    CSSOMString Text;

    KRYS_NODISCARD bool operator==(const CounterStyleSymbol &) const noexcept = default;

    KRYS_NODISCARD CSSOMString CssText() const noexcept;
  };

  using CounterStyleAdditiveSymbols = List<Pair<CounterStyleSymbol, uint32>>;

  /// @brief The keywords that can be used as values for the counter-style `system` descriptor.
  /// @see https://www.w3.org/TR/css-counter-styles-3/#counter-style-system
  enum class CounterStyleSystem : uint8
  {
    Cyclic,
    Numeric,
    Alphabetic,
    Symbolic,
    Additive,
    Fixed,
    DisclosureClosed,
    DisclosureOpen,
    SimplifiedChineseInformal,
    SimplifiedChineseFormal,
    TraditionalChineseInformal,
    TraditionalChineseFormal,
    EthiopicNumeric,
    Extends,
  };

  enum class CounterStyleSpeakAs : uint8
  {
    Auto,
    Bullets,
    Numbers,
    Words,
    SpellOut,
    CounterStyleNameReference,
  };

  struct CounterStylePad
  {
    uint32 PadMinimumLength {0};
    CounterStyleSymbol PadSymbol;

    KRYS_NODISCARD bool operator==(const CounterStylePad &) const noexcept = default;

    KRYS_NODISCARD CSSOMString CssText() const noexcept;
  };

  struct CounterStyleNegativeSymbols
  {
    CounterStyleSymbol Prefix {false, u8"-"};
    CounterStyleSymbol Suffix;
    /// @brief Whether the descriptor gave a suffix, which serialisation keeps.
    bool HasSuffix {false};

    KRYS_NODISCARD bool operator==(const CounterStyleNegativeSymbols &) const noexcept = default;
  };

  /// @brief The descriptors of a `@counter-style` rule.
  struct CounterStyleDescriptors
  {
    CounterStyleName Name;
    CounterStyleSystem System;
    CounterStyleNegativeSymbols NegativeSymbols;
    CounterStyleSymbol Prefix;
    CounterStyleSymbol Suffix;
    CounterStyleRanges Ranges;
    CounterStylePad Pad;
    CounterStyleName FallbackName;
    List<CounterStyleSymbol> Symbols;
    CounterStyleAdditiveSymbols AdditiveSymbols;
    CounterStyleSpeakAs SpeakAs;
    CounterStyleName ExtendsName;
    int32 FixedSystemFirstSymbolValue;
    EnumSet<DescriptorId> ExplicitlySetDescriptors;
    bool IsExtendedResolved {false};

    // Create() is preferred here rather than a custom constructor, so that the struct still classifies as an
    // aggregate.
    KRYS_NODISCARD static CounterStyleDescriptors
      Create(CounterStyleName name, const specified::CounterStyleDescriptors &specified) noexcept;

    KRYS_NODISCARD bool operator==(const CounterStyleDescriptors &other) const noexcept
    {
      // Intentionally doesn't check IsExtendedResolved.
      return Name == other.Name && System == other.System && NegativeSymbols == other.NegativeSymbols
             && Prefix == other.Prefix && Suffix == other.Suffix && Ranges == other.Ranges && Pad == other.Pad
             && FallbackName == other.FallbackName && Symbols == other.Symbols
             && AdditiveSymbols == other.AdditiveSymbols && SpeakAs == other.SpeakAs
             && ExtendsName == other.ExtendsName
             && FixedSystemFirstSymbolValue == other.FixedSystemFirstSymbolValue
             && ExplicitlySetDescriptors == other.ExplicitlySetDescriptors;
    }

    KRYS_NODISCARD bool IsValid() const noexcept;

    KRYS_NODISCARD static bool
      AreSymbolsValidForSystem(CounterStyleSystem system, const List<CounterStyleSymbol> &symbols,
                               const CounterStyleAdditiveSymbols &additiveSymbols) noexcept;

    void SetName(CounterStyleName name) noexcept;

    void SetSystemData(const CounterStyleSystemData &systemData) noexcept;

    void SetNegative(CounterStyleNegativeSymbols negative) noexcept;

    void SetPrefix(CounterStyleSymbol prefix) noexcept;

    void SetSuffix(CounterStyleSymbol suffix) noexcept;

    void SetRanges(CounterStyleRanges ranges) noexcept;

    void SetPad(CounterStylePad pad) noexcept;

    void SetFallbackName(CounterStyleName name) noexcept;

    void SetSymbols(List<CounterStyleSymbol> symbols) noexcept;

    void SetAdditiveSymbols(CounterStyleAdditiveSymbols additiveSymbols) noexcept;

    KRYS_NODISCARD CSSOMString NameCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString SystemCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString NegativeCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString PrefixCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString SuffixCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString RangesCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString PadCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString FallbackCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString SymbolsCSSText() const noexcept;

    KRYS_NODISCARD CSSOMString AdditiveSymbolsCSSText() const noexcept;
  };

  KRYS_NODISCARD CounterStyleSystem
    ToCounterStyleSystem(const specified::CounterStyleSystemDescriptor &system) noexcept;

  /// @brief The name @p system extends (`decimal` unless it's `extends`) and its first symbol's value (1
  /// unless it's `fixed` with another).
  KRYS_NODISCARD CounterStyleSystemData
    ToCounterStyleSystemData(const specified::CounterStyleSystemDescriptor &system) noexcept;

  KRYS_NODISCARD CounterStyleRanges
    ToCounterStyleRanges(const specified::CounterStyleRangeDescriptor &range) noexcept;

  KRYS_NODISCARD CounterStyleAdditiveSymbols
    ToCounterStyleAdditiveSymbols(const specified::AdditiveSymbols &symbols) noexcept;

  KRYS_NODISCARD CounterStylePad ToCounterStylePad(const specified::CounterStylePad &pad) noexcept;

  KRYS_NODISCARD CounterStyleNegativeSymbols
    ToCounterStyleNegativeSymbols(const specified::CounterStyleNegative &negative) noexcept;

  KRYS_NODISCARD CounterStyleSymbol
    ToCounterStyleSymbol(const specified::CounterStyleSymbol &symbol) noexcept;

  KRYS_NODISCARD List<CounterStyleSymbol>
    ToCounterStyleSymbols(const specified::CounterStyleSymbols &symbols) noexcept;
}
