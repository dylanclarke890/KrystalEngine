#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/CounterStyles/Specified/Types/CounterStyleName.hpp"
#include "Krystal.Web/CSS/Lists/Specified/Types/CounterName.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief The default style (`decimal`) is left out.
  /// @grammar <counter()> = counter( <counter-name>, <counter-style>? )
  /// @see https://drafts.csswg.org/css-lists-3/#funcdef-counter
  // FIXME: Hold symbols() once <counter-style> supports it.
  struct CounterFunction
      : Function<keywords::Counter, CommaSeparated<AggregateTuple<CounterName, Maybe<CounterStyleName>>>>
  {
  };
}

namespace krys::web::css::traits
{
  /// @brief As its function, without the default style.
  template <>
  struct Parse<specified::CounterFunction>
  {
    KRYS_NODISCARD Maybe<specified::CounterFunction> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };
}
