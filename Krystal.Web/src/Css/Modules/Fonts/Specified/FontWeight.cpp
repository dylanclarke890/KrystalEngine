#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::FontWeight>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::FontWeight>
    ConsumeSpecified<css::specified::FontWeight>(TokenRange &, PropertyParserState &) noexcept;
}
