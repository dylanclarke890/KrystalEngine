#pragma once

#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'syntax'> = <string>
  /// @see https://drafts.css-houdini.org/css-properties-values-api-1/#descdef-property-syntax
  // FIXME: Support the draft's statement form of @property, `@property <custom-property-name> <css-type>?
  // [: <declaration-value>?]?;`.
  using PropertySyntax = CSSOMStringAtom;
}
