#include "Krystal.Web/Css/Modules/Text/Specified/TabSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::TabSize>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::TabSize>
    ConsumeSpecified<css::specified::TabSize>(TokenRange &, PropertyParserState &) noexcept;
}
