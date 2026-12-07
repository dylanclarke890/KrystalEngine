#include "Krystal.Web/Css/Modules/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::LineWidth>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::LineWidth>(TokenRange &,
                                                                      PropertyParserState &) noexcept;
}
