#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::TextDecorationThickness>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value>
    ConsumeTypedValue<css::specified::TextDecorationThickness>(TokenRange &, PropertyParserState &) noexcept;
}
