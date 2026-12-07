#include "Krystal.Web/Css/Modules/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::LineHeight>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::LineHeight>
    ConsumeSpecified<css::specified::LineHeight>(TokenRange &, PropertyParserState &) noexcept;
}
