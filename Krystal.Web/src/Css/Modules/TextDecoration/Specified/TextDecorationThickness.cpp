#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TextDecorationThickness>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::TextDecorationThickness>
    ConsumeSpecified<css::specified::TextDecorationThickness>(TokenRange &, PropertyParserState &) noexcept;
}
