#include "Krystal.Web/Css/Modules/Values/Specified/StringOrAuto.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::StringOrAuto>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::StringOrAuto>
    ConsumeSpecified<css::specified::StringOrAuto>(TokenRange &, PropertyParserState &) noexcept;
}
