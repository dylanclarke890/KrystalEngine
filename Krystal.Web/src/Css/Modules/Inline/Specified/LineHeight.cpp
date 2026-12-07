#include "Krystal.Web/Css/Modules/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::LineHeight>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::LineHeight>(TokenRange &,
                                                                       PropertyParserState &) noexcept;
}
