#include "Krystal.Web/Css/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::HyphenateLimitChars>;
  template struct SpecifiedType<specified::HyphenateLimitLines>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::HyphenateLimitLines>
    ConsumeSpecified<css::specified::HyphenateLimitLines>(TokenRange &, PropertyParserState &) noexcept;
}
