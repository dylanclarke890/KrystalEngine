#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleName.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // fixed <integer>?
  struct FixedCounterStyleSystem : Sequence<keywords::Fixed, Maybe<Integer<>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const keywords::Fixed &Fixed() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<Integer<>> &FirstSymbolValue() const noexcept
    {
      return Get<1>();
    }
  };

  // extends <counter-style-name>
  struct ExtendsCounterStyleSystem : Sequence<keywords::Extends, CounterStyleName>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const keywords::Extends &Extends() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const CounterStyleName &Name() const noexcept
    {
      return Get<1>();
    }
  };

  // <'system'> = cyclic | numeric | alphabetic | symbolic | additive | [ fixed <integer>? ] | [ extends
  //              <counter-style-name> ]
  // https://drafts.csswg.org/css-counter-styles-3/#counter-style-system
  /// @brief With the UA sheet's internal systems.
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
