#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Generic/CommaSeparatedTuple.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <attr()> = attr( <attr-name> <attr-type>? , <declaration-value>? )
  // https://drafts.csswg.org/css-values-5/#funcdef-attr
  /// @brief The attribute's name, and the fallback string if it isn't empty.
  // FIXME: Support namespaces, <attr-type> and any fallback value.
  using AttrFunction =
    FunctionNotation<ValueId::Attr, CommaSeparatedTuple<CustomIdentifier, Maybe<CSSOMString>>>;
}
