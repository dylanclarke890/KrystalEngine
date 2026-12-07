#include "Krystal.Web/Css/Modules/Align/Specified/GapGutter.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::GapGutter>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::GapGutter>
    ConsumeSpecified<css::specified::GapGutter>(TokenRange &, PropertyParserState &) noexcept;
}
