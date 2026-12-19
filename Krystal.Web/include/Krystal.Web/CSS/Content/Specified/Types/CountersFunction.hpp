#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/CounterStyles/Specified/Types/CounterStyleName.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Lists/Specified/Types/CounterName.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief The default style (`decimal`) is left out.
  /// @grammar <counters()> = counters( <counter-name>, <string>, <counter-style>? )
  /// @see https://drafts.csswg.org/css-lists-3/#funcdef-counters
  // FIXME: Hold symbols() once <counter-style> supports it.
  struct CountersFunction
      : Function<keywords::Counters,
                 CommaSeparated<AggregateTuple<CounterName, CSSOMStringAtom, Maybe<CounterStyleName>>>>
  {
  };
}

namespace krys::web::css::traits
{
  /// @brief As its function, without the default style.
  template <>
  struct Parse<specified::CountersFunction>
  {
    KRYS_NODISCARD Maybe<specified::CountersFunction> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };
}
