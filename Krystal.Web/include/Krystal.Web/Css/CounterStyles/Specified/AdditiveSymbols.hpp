#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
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

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::AdditiveSymbol>
  {
    KRYS_NODISCARD Maybe<specified::AdditiveSymbol> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::AdditiveSymbols>
  {
    KRYS_NODISCARD Maybe<specified::AdditiveSymbols> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::AdditiveSymbol> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AdditiveSymbols);
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::AdditiveSymbol, 2)
