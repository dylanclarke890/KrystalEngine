#include "Krystal.Web/Css/Modules/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::HyphenateLimitChars>;
  template class TypedValue<specified::HyphenateLimitLines>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value>
    ConsumeTypedValue<css::specified::HyphenateLimitLines>(TokenRange &, PropertyParserState &) noexcept;
}
