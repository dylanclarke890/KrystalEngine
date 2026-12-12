#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleName.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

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
    CounterStyleName Name;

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
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FixedCounterStyleSystem> : ParseParts<specified::FixedCounterStyleSystem>
  {
  };

  template <>
  struct Parse<specified::ExtendsCounterStyleSystem> : ParseParts<specified::ExtendsCounterStyleSystem>
  {
  };

  template <>
  struct Parse<specified::CounterStyleSystemDescriptor>
  {
    KRYS_NODISCARD Maybe<specified::CounterStyleSystemDescriptor>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::FixedCounterStyleSystem> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Serialise<specified::ExtendsCounterStyleSystem> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FixedCounterStyleSystem, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ExtendsCounterStyleSystem, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterStyleSystemDescriptor);
