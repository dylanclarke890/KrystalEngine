#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/CounterStyles/Specified/Types/AdditiveSymbol.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'additive-symbols'> = [ <integer [0,∞]> && <symbol> ]#
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-additive-symbols
  struct AdditiveSymbols
  {
    CommaSeparated<SmallList<AdditiveSymbol, 0>> Value;

    KRYS_NODISCARD bool operator==(const AdditiveSymbols &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::AdditiveSymbols> : TupleShape<&specified::AdditiveSymbols::Value>
  {
  };

  /// @brief As its list, whose weights must strictly descend.
  template <>
  struct Parse<specified::AdditiveSymbols>
  {
    KRYS_NODISCARD Maybe<specified::AdditiveSymbols> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };
}
