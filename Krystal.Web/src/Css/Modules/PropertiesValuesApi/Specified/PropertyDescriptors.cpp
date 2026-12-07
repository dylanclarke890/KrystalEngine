#include "Krystal.Web/Css/Modules/PropertiesValuesApi/Specified/PropertyDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::PropertySyntax>;
  template class TypedValue<specified::PropertyInherits>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::PropertySyntax>(TokenRange &,
                                                                           PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValue<css::specified::PropertyInherits>(TokenRange &,
                                                                             PropertyParserState &) noexcept;
}
