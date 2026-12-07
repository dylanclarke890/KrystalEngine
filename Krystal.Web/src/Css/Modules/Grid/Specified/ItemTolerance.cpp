#include "Krystal.Web/Css/Modules/Grid/Specified/ItemTolerance.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::ItemTolerance>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::ItemTolerance>
    ConsumeSpecified<css::specified::ItemTolerance>(TokenRange &, PropertyParserState &) noexcept;
}
