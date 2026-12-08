#include "Krystal.Web/Css/PropertiesValuesApi/Specified/PropertyDescriptors.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template Maybe<css::specified::PropertySyntax>
    Parse<css::specified::PropertySyntax>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::PropertyInherits>
    Parse<css::specified::PropertyInherits>(TokenRange &, PropertyParserState &) noexcept;
}
