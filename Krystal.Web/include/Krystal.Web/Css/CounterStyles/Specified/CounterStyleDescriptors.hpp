#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // fixed <integer>?
  struct FixedCounterStyleSystem
  {
    keywords::Fixed Fixed;
    Maybe<Integer<>> FirstSymbolValue;

    KRYS_NODISCARD bool operator==(const FixedCounterStyleSystem &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FixedCounterStyleSystem &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Fixed;
    }
    else if constexpr (I == 1)
    {
      return value.FirstSymbolValue;
    }
  }

  // extends <counter-style-name>
  struct ExtendsCounterStyleSystem
  {
    keywords::Extends Extends;
    CustomIdentifier Name;

    KRYS_NODISCARD bool operator==(const ExtendsCounterStyleSystem &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ExtendsCounterStyleSystem &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Extends;
    }
    else if constexpr (I == 1)
    {
      return value.Name;
    }
  }

  // <'system'> = cyclic | numeric | alphabetic | symbolic | additive | [ fixed <integer>? ] | [ extends
  //              <counter-style-name> ]
  // https://drafts.csswg.org/css-counter-styles-3/#counter-style-system
  /// @brief With the UA sheet's internal systems.
  struct CounterStyleSystemDescriptor
  {
    Variant<keywords::Cyclic, keywords::Numeric, keywords::Alphabetic, keywords::Symbolic, keywords::Additive,
            keywords::InternalDisclosureClosed, keywords::InternalDisclosureOpen,
            keywords::InternalSimplifiedChineseInformal, keywords::InternalSimplifiedChineseFormal,
            keywords::InternalTraditionalChineseInformal, keywords::InternalTraditionalChineseFormal,
            keywords::InternalEthiopicNumeric, FixedCounterStyleSystem, ExtendsCounterStyleSystem>
      Value;

    KRYS_NODISCARD bool operator==(const CounterStyleSystemDescriptor &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterStyleSystemDescriptor, Value);

  // <integer> | infinite
  using CounterStyleRangeBound = Variant<keywords::Infinite, Integer<>>;

  // [ <integer> | infinite ]{2}
  struct CounterStyleRange
  {
    CounterStyleRangeBound Lower;
    CounterStyleRangeBound Upper;

    KRYS_NODISCARD bool operator==(const CounterStyleRange &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CounterStyleRange &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Lower;
    }
    else if constexpr (I == 1)
    {
      return value.Upper;
    }
  }

  // <'range'> = [ [ <integer> | infinite ]{2} ]# | auto
  // https://drafts.csswg.org/css-counter-styles-3/#counter-style-range
  struct CounterStyleRangeDescriptor
  {
    Variant<keywords::Auto, CommaSeparated<SmallList<CounterStyleRange, 0>>> Value;

    KRYS_NODISCARD bool operator==(const CounterStyleRangeDescriptor &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterStyleRangeDescriptor, Value);

  // <symbol> = <string> | <image> | <custom-ident>
  // https://drafts.csswg.org/css-counter-styles-3/#typedef-symbol
  using CounterStyleSymbol = Variant<CSSOMStringAtom, Image, CustomIdentifier>;

  // <'symbols'> = <symbol>+
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-symbols
  using CounterStyleSymbols = SpaceSeparated<SmallList<CounterStyleSymbol, 0>>;

  // <'negative'> = <symbol> <symbol>?
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-negative
  struct CounterStyleNegative
  {
    CounterStyleSymbol Prefix;
    Maybe<CounterStyleSymbol> Suffix;

    KRYS_NODISCARD bool operator==(const CounterStyleNegative &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CounterStyleNegative &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Prefix;
    }
    else if constexpr (I == 1)
    {
      return value.Suffix;
    }
  }

  // <'pad'> = <integer [0,∞]> && <symbol>
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-pad
  struct CounterStylePad
  {
    Integer<NonNegative> MinimumLength;
    CounterStyleSymbol Symbol;

    KRYS_NODISCARD bool operator==(const CounterStylePad &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const CounterStylePad &value) noexcept
  {
    if constexpr (!I)
    {
      return value.MinimumLength;
    }
    else if constexpr (I == 1)
    {
      return value.Symbol;
    }
  }

  // <'fallback'> = <counter-style-name>
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-fallback
  using CounterStyleFallback = CustomIdentifier;

  // <'speak-as'> = auto | bullets | numbers | words | spell-out | <counter-style-name>
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-speak-as
  using CounterStyleSpeakAs = Variant<keywords::Auto, keywords::Bullets, keywords::Numbers, keywords::Words,
                                      keywords::SpellOut, CustomIdentifier>;

  /// @brief `<integer [0,∞]> && <symbol>`, serialised weight first.
  struct AdditiveSymbol
  {
    Integer<NonNegative> Weight;
    CounterStyleSymbol Symbol;

    KRYS_NODISCARD bool operator==(const AdditiveSymbol &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const AdditiveSymbol &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Weight;
    }
    else if constexpr (I == 1)
    {
      return value.Symbol;
    }
  }

  // <'additive-symbols'> = [ <integer [0,∞]> && <symbol> ]#
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-additive-symbols
  struct AdditiveSymbols
  {
    CommaSeparated<SmallList<AdditiveSymbol, 0>> Value;

    KRYS_NODISCARD bool operator==(const AdditiveSymbols &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AdditiveSymbols, Value);
}

namespace krys::web::css
{
  template <>
  struct traits::Serialise<specified::FixedCounterStyleSystem> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::ExtendsCounterStyleSystem> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::CounterStyleRange> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::CounterStyleNegative> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::CounterStylePad> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct traits::Serialise<specified::AdditiveSymbol> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  // Instantiated in CounterStyleDescriptors.cpp, with the serialisation and visitation of the types they
  // hold.
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FixedCounterStyleSystem, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ExtendsCounterStyleSystem, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterStyleRange, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterStyleSystemDescriptor);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterStyleRangeDescriptor);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AdditiveSymbols);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterStyleNegative, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterStylePad, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::AdditiveSymbol, 2)
