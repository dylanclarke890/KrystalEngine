#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // <attr()> = attr( <attr-name> <attr-type>? , <declaration-value>? )
  // https://drafts.csswg.org/css-values-5/#funcdef-attr
  /// @brief The attribute's name, and the fallback string if it isn't empty.
  // FIXME: Support namespaces, <attr-type> and any fallback value.
  using AttrFunction =
    FunctionNotation<ValueId::Attr, CommaSeparated<std::tuple<CustomIdentifier, Maybe<CSSOMString>>>>;
}
