#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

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
    Variant<keywords::Auto, CommaSeparatedList<CounterStyleRange>> Value;

    KRYS_NODISCARD bool operator==(const CounterStyleRangeDescriptor &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterStyleRangeDescriptor, Value);

  /// @brief `<integer [0,∞]> && <symbol>`, serialised weight first.
  struct AdditiveSymbol
  {
    Integer<NonNegative> Weight;
    // FIXME: Hold a typed <symbol> once symbols parse into one.
    Ref<css::Value> Symbol;

    KRYS_NODISCARD bool operator==(const AdditiveSymbol &other) const noexcept
    {
      return Weight == other.Weight && Symbol->Equals(*other.Symbol);
    }
  };

  // <'additive-symbols'> = [ <integer [0,∞]> && <symbol> ]#
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-additive-symbols
  struct AdditiveSymbols
  {
    CommaSeparatedList<AdditiveSymbol> Value;

    KRYS_NODISCARD bool operator==(const AdditiveSymbols &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AdditiveSymbols, Value);
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::AdditiveSymbol>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::AdditiveSymbol &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::AdditiveSymbol>
  {
    void operator()(ComputedStyleDependencies &dependencies, const specified::AdditiveSymbol &value) noexcept
    {
      value.Symbol->CollectComputedStyleDependencies(dependencies);
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::AdditiveSymbol>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
                               const specified::AdditiveSymbol &value) noexcept
    {
      return func(*value.Symbol);
    }
  };

  // Instantiated in CounterStyleDescriptors.cpp, with the serialisation and visitation of the types they
  // hold.
  extern template class TypedValue<specified::CounterStyleSystemDescriptor>;
  extern template class TypedValue<specified::CounterStyleRangeDescriptor>;
  extern template class TypedValue<specified::AdditiveSymbols>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FixedCounterStyleSystem, 2)
KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ExtendsCounterStyleSystem, 2)
KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::CounterStyleRange, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterStyleSystemDescriptor);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterStyleRangeDescriptor);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AdditiveSymbols);
