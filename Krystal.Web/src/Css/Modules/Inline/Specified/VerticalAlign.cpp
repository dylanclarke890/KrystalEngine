#include "Krystal.Web/Css/Modules/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::VerticalAlign>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::VerticalAlign>
    ConsumeSpecified<css::specified::VerticalAlign>(TokenRange &, PropertyParserState &) noexcept;
}
