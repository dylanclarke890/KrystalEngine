#include "Krystal.Web/Css/Modules/Overflow/Specified/BlockEllipsis.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::BlockEllipsis>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::BlockEllipsis>
    ConsumeSpecified<css::specified::BlockEllipsis>(TokenRange &, PropertyParserState &) noexcept;
}
