#include "Krystal.Web/Css/Modules/Compositing/Specified/BackgroundBlendMode.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::BackgroundBlendMode>;
  template struct SpecifiedType<CommaSeparatedList<specified::BackgroundBlendMode>>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::BackgroundBlendMode>
    ConsumeSpecified<css::specified::BackgroundBlendMode>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::BackgroundBlendMode>>
    ConsumeSpecifiedList<css::specified::BackgroundBlendMode>(TokenRange &, PropertyParserState &) noexcept;
}
