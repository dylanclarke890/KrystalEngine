#include "Krystal.Web/Css/Modules/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::VerticalAlign>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::VerticalAlign>(TokenRange &,
                                                                          PropertyParserState &) noexcept;
}
