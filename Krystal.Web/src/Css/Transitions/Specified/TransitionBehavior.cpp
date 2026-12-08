#include "Krystal.Web/Css/Transitions/Specified/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::TransitionBehavior>>;

  template Maybe<css::specified::TransitionBehavior>
    Parse<css::specified::TransitionBehavior>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::TransitionBehavior>>
    ParseList<css::specified::TransitionBehavior>(TokenRange &, PropertyParserState &) noexcept;
}
