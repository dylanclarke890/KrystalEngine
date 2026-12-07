#include "Krystal.Web/Css/Modules/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::Zoom>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::Zoom>(TokenRange &,
                                                                 PropertyParserState &) noexcept;
}
