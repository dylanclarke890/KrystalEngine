#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::FontWidth>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::FontWidth>(TokenRange &,
                                                                      PropertyParserState &) noexcept;
}
