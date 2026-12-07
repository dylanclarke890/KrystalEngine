#include "Krystal.Web/Css/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::LineWidth>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::LineWidth>
    ConsumeSpecified<css::specified::LineWidth>(TokenRange &, PropertyParserState &) noexcept;
}
