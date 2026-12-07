#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'syntax'> = <string>
  // https://drafts.css-houdini.org/css-properties-values-api/#the-syntax-descriptor
  using PropertySyntax = CSSOMStringAtom;

  // <'inherits'> = true | false
  // https://drafts.css-houdini.org/css-properties-values-api/#inherits-descriptor
  using PropertyInherits = Variant<keywords::True, keywords::False>;
}

namespace krys::web::css
{
  // Instantiated in PropertyDescriptors.cpp.
  extern template class TypedValue<specified::PropertySyntax>;
  extern template class TypedValue<specified::PropertyInherits>;
}
