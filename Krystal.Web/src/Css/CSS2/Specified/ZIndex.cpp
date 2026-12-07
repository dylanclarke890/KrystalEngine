#include "Krystal.Web/Css/CSS2/Specified/ZIndex.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ZIndex>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::ZIndex>
    ConsumeSpecified<css::specified::ZIndex>(TokenRange &, PropertyParserState &) noexcept;
}
