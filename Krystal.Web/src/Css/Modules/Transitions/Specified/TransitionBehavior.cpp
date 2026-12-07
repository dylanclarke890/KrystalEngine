#include "Krystal.Web/Css/Modules/Transitions/Specified/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::TransitionBehavior>;
  template struct SpecifiedType<CommaSeparatedList<specified::TransitionBehavior>>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::TransitionBehavior>
    ConsumeSpecified<css::specified::TransitionBehavior>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::TransitionBehavior>>
    ConsumeSpecifiedList<css::specified::TransitionBehavior>(TokenRange &, PropertyParserState &) noexcept;
}
