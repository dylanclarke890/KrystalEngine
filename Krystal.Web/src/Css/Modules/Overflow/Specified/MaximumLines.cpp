#include "Krystal.Web/Css/Modules/Overflow/Specified/MaximumLines.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::MaximumLines>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::MaximumLines>
    ConsumeSpecified<css::specified::MaximumLines>(TokenRange &, PropertyParserState &) noexcept;
}
