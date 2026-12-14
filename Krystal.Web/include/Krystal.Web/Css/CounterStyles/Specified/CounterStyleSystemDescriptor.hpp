#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/Types/ExtendsCounterStyleSystem.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/Types/FixedCounterStyleSystem.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // <'system'> = cyclic | numeric | alphabetic | symbolic | additive | [ fixed <integer>? ] | [ extends
  //              <counter-style-name> ]
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-system
  /// @brief With the UA sheet's internal systems, which are non-standard.
  struct CounterStyleSystemDescriptor
      : OneOf<keywords::Cyclic, keywords::Numeric, keywords::Alphabetic, keywords::Symbolic,
              keywords::Additive, keywords::InternalDisclosureClosed, keywords::InternalDisclosureOpen,
              keywords::InternalSimplifiedChineseInformal, keywords::InternalSimplifiedChineseFormal,
              keywords::InternalTraditionalChineseInformal, keywords::InternalTraditionalChineseFormal,
              keywords::InternalEthiopicNumeric, FixedCounterStyleSystem, ExtendsCounterStyleSystem>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterStyleSystemDescriptor>
  {
    KRYS_NODISCARD Maybe<specified::CounterStyleSystemDescriptor>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}
