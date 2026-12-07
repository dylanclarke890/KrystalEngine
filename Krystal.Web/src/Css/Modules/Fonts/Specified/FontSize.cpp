#include "Krystal.Web/Css/Modules/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::FontSize>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::FontSize>(TokenRange &,
                                                                     PropertyParserState &) noexcept;
}
