#include "Krystal.Web/Css/Modules/CSS2/Specified/ZIndex.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::ZIndex>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::ZIndex>(TokenRange &,
                                                                   PropertyParserState &) noexcept;
}
