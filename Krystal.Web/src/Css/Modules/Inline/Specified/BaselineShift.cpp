#include "Krystal.Web/Css/Modules/Inline/Specified/BaselineShift.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::BaselineShift>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::BaselineShift>(TokenRange &,
                                                                          PropertyParserState &) noexcept;
}
