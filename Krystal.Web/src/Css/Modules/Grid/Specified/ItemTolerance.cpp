#include "Krystal.Web/Css/Modules/Grid/Specified/ItemTolerance.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::ItemTolerance>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::ItemTolerance>(TokenRange &,
                                                                          PropertyParserState &) noexcept;
}
