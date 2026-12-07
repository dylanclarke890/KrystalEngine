#include "Krystal.Web/Css/Inline/Specified/BaselineShift.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::BaselineShift>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::BaselineShift>
    ConsumeSpecified<css::specified::BaselineShift>(TokenRange &, PropertyParserState &) noexcept;
}
