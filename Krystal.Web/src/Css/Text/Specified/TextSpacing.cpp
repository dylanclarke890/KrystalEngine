#include "Krystal.Web/Css/Text/Specified/TextSpacing.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TextSpacing>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::TextSpacing>
    ConsumeSpecified<css::specified::TextSpacing>(TokenRange &, PropertyParserState &) noexcept;
}
