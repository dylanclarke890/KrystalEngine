#include "Krystal.Web/Css/Modules/Overflow/Specified/MaximumLines.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::MaximumLines>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::MaximumLines>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
}
