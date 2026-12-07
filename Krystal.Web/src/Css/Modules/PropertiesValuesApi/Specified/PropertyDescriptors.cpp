#include "Krystal.Web/Css/Modules/PropertiesValuesApi/Specified/PropertyDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::PropertySyntax>;
  template class TypedValue<specified::PropertyInherits>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::PropertySyntax>
    ConsumeSpecified<css::specified::PropertySyntax>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::PropertyInherits>
    ConsumeSpecified<css::specified::PropertyInherits>(TokenRange &, PropertyParserState &) noexcept;
}
