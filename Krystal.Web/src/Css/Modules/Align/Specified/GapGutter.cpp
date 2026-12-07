#include "Krystal.Web/Css/Modules/Align/Specified/GapGutter.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::GapGutter>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::GapGutter>(TokenRange &,
                                                                      PropertyParserState &) noexcept;
}
