#include "Krystal.Web/Css/Modules/Transitions/Specified/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::TransitionBehavior>;
  template class TypedValue<CommaSeparatedList<specified::TransitionBehavior>>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value>
    ConsumeTypedValue<css::specified::TransitionBehavior>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::TransitionBehavior>(TokenRange &, PropertyParserState &) noexcept;
}
