#include "Krystal.Web/Css/Modules/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::HyphenateLimitChars>;
  template class TypedValue<specified::HyphenateLimitLines>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::HyphenateLimitLines>
    ConsumeSpecified<css::specified::HyphenateLimitLines>(TokenRange &, PropertyParserState &) noexcept;
}
