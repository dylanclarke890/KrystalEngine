#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @grammar <counter-style-name> = <custom-ident>, other than `none`
  /// @see https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style-name
  // FIXME: Take symbols() where a <counter-style> is taken: <counter-style> = <counter-style-name> |
  // <symbols()>.
  /// @brief A predefined style's name is lowercase.
  struct CounterStyleName : CustomIdentifierExcluding<keywords::None>
  {
    KRYS_NODISCARD bool operator==(const CounterStyleName &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  /// @brief As a `<custom-ident>` other than `none`, lowercasing a predefined style's name.
  template <>
  struct Parse<specified::CounterStyleName>
  {
    KRYS_NODISCARD Maybe<specified::CounterStyleName> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::CounterStyleName> : Serialise<CustomIdentifier>
  {
  };

  template <>
  struct CollectDependencies<specified::CounterStyleName> : CollectDependencies<CustomIdentifier>
  {
  };
}
